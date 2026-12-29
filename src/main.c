// SPDX-License-Identifier: GPL-3.0-or-later
// Native HappyScreen application. No framebuffer, evdev, network, mixer or PWM.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include "doomgeneric.h"
#include "doomkeys.h"
#include "doomdef.h"
#include "doomstat.h"
#include "g_game.h"
#include "m_menu.h"
#ifndef C5_HOST
#include "happyapp.h"
static happy_app app;
#else
static uint32_t virtual_time=100;
static uint32_t host_pixels[512*256];
#endif

enum { W=512,H=256, HOME,TEST,PLAY,WAIT };
enum { NAVY=0x08131c,STEEL=0x183241,BLUE=0x294b5e,INK=0x03212a,MUTE=0x91b0be,
       ICE=0xe4f4f6,MINT=0x53eee0,AMBER=0xffb052,CORAL=0xf87554 };
static uint32_t *fb;
static int mode=WAIT, selected, auto_fire, down, tx,ty, asked, mapnum=1;
static int score, health=100, rounds=50, fps, framecount, avail, targets;
static uint32_t fps_base, last_check, last_good, token;
static int pending, valid, request_play, quitting;
static char *wads[]={NULL,"freedoom1.wad","freedoom2.wad","DOOM.WAD","DOOM2.WAD","doom.wad","doom2.wad"};
static const char *title(int w){
    return w==1?"PHASE 1":w==2?"PHASE 2":"IWAD";
}
static int installed[7],nwad;
static const char *glyphs="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789./:-+<>!";
static const uint8_t font[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},{30,17,17,17,17,17,30},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{15,16,16,23,17,17,15},{17,17,17,31,17,17,17},
 {31,4,4,4,4,4,31},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{0,0,0,0,0,12,12},{1,1,2,4,8,16,16},
 {0,4,4,0,4,4,0},{0,0,0,31,0,0,0},{0,4,4,31,4,4,0},{2,4,8,16,8,4,2},{8,4,2,1,2,4,8},{4,4,4,4,4,0,4}
};
static void box(int x,int y,int w,int h,uint32_t col) {
    if(x<0||y<0||x+w>W||y+h>H||w<1||h<1)return;
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)fb[j*W+i]=col;
}
static void label(int x,int y,int scale,uint32_t color,const char *s) {
    for(;*s;s++,x+=6*scale){
        char k=(*s>='a'&&*s<='z')?*s-32:*s;
        const char *pos=strchr(glyphs,k);
        if(!pos)continue;
        for(int i=0;i<7;i++)for(int j=0;j<5;j++)
            if(font[pos-glyphs][i]&(16>>j))box(x+j*scale,y+i*scale,scale,scale,color);
    }
}
static int inside(int x,int y,int w,int h){return tx>=x&&tx<x+w&&ty>=y&&ty<y+h;}
static void button(int x,int y,int w,int h,const char *s,int z,uint32_t bg){
    if(down&&inside(x,y,w,h))bg=ICE;
    box(x+3,y,w-6,h,bg);box(x,y+3,w,h-6,bg);
    label(x+(w-(int)strlen(s)*6*z+z)/2,y+(h-7*z)/2,z,bg==STEEL||bg==BLUE?ICE:INK,s);
}
static uint32_t tick(void){
#ifdef C5_HOST
    return virtual_time;
#else
    struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint32_t)t.tv_sec*1000+(uint32_t)t.tv_nsec/1000000;
#endif
}
static void finish(const char *why) {
    quitting=1;
#ifndef C5_HOST
    char out[100];snprintf(out,sizeof out,"{\"exit\":true,\"reason\":\"%s\"}",why);
    happy_send(&app,out);
    _exit(0);
#else
    (void)why;
#endif
}
static int memory(void){
#ifdef C5_HOST
    return avail;
#else
    FILE *f=fopen("/proc/meminfo","r"); if(!f)return 0;
    char buf[100]; int kb=0;
    while(fgets(buf,sizeof buf,f))if(sscanf(buf,"MemAvailable: %d kB",&kb)==1)break;
    fclose(f);return kb/1024;
#endif
}
static void heartbeat(void){
    uint32_t now=tick();
    if((valid && now-last_good>2500) || (pending&&now-last_check>2200)){
        finish("timeout");return;
    }
    if(!pending && (!valid||now-last_check>=1000)){
        avail=memory();
        if(avail<48){finish("memory");return;}
        pending=1;last_check=now;token=(token+1)%10000000;
#ifndef C5_HOST
        char b[64];snprintf(b,sizeof b,"{\"check\":%u}",token);happy_send(&app,b);
#endif
    }
}
static void accept(unsigned n) {
    if(!pending||n!=token||tick()-last_check>2200)return;
    pending=0;valid=1;last_good=last_check;
    if(mode==WAIT)mode=HOME;
}
static void find_wads(void){
    for(int i=1;i<7;i++){
        struct stat st; if(stat(wads[i],&st)||!S_ISREG(st.st_mode)||st.st_size<4096||st.st_size>64000000)continue;
        char hdr[4];FILE *f=fopen(wads[i],"rb");if(!f)continue;
        int ok=fread(hdr,1,4,f)==4&&!memcmp(hdr,"IWAD",4);fclose(f);
        if(ok)installed[nwad++]=i;
    }
}
static int held[256],reported[256],press_once[256];
static uint32_t latched[256];
static void key(int k,int state){ if(state&&!held[k])press_once[k]=1;held[k]=state; }
static void release(void){
    memset(held,0,sizeof held); if(auto_fire)key(KEY_FIRE,1);
}
int DG_GetKey(int *pressed,unsigned char *k){
    for(int i=1;i<256;i++){
        if(press_once[i]||held[i]!=reported[i]){
            // The engine drains all events before sampling a tic. Don't let a
            // short tap cancel itself in that same tic, even at low FPS.
            if(!held[i]&&!press_once[i]&&(uint32_t)(tick()-latched[i])<75)continue;
            *k=(unsigned char)i; *pressed=reported[i]=held[i]||press_once[i];
            if(*pressed)latched[i]=tick();
            press_once[i]=0;return 1;
        }
    }
    return 0;
}
#include "menu.h"
static void draw(void){
    uint32_t now=tick();
    framecount++;
    if(now-fps_base>=1000){fps=(int)(framecount*1000/(now-fps_base));fps_base=now;framecount=0;}
    char b[88];box(0,0,W,H,NAVY);
    if(mode==PLAY){
        for(int y=0;y<200;y++)memcpy(fb+(y+28)*W+96,DG_ScreenBuffer+y*320,320*4);
        label(9,9,1,MINT,title(installed[selected]));
        label(96,11,1,MUTE,"HP");
        snprintf(b,sizeof b,"%d",health);label(126,7,2,health<30?CORAL:MINT,b);
        label(171,11,1,MUTE,"AMMO");
        snprintf(b,sizeof b,"%d",rounds);label(203,7,2,AMBER,b);
        snprintf(b,sizeof b,"%d/%d",score,targets);label(261,7,2,ICE,b);
        snprintf(b,sizeof b,"%02d FPS",fps); label(374,11,1,MUTE,b);
        button(425,5,82,31,"EXIT",2,CORAL);
        button(5,33,84,35,"MAP",2,BLUE);
        button(5,78,84,48,"FORWARD",2,held[KEY_UPARROW]?MINT:STEEL);
        button(5,131,40,49,"<",3,held[KEY_LEFTARROW]?MINT:BLUE);
        button(49,131,40,49,">",3,held[KEY_RIGHTARROW]?MINT:BLUE);
        button(5,185,84,43,"BACK",2,held[KEY_DOWNARROW]?MINT:STEEL);
        button(425,43,82,37,"USE",2,BLUE);
        button(425,85,82,37,"WEAPON",2,STEEL);
        button(425,128,82,39,"AUTO",2,auto_fire?MINT:BLUE);
        button(425,173,82,55,"FIRE",2,AMBER);
        label(103,238,1,MUTE,"TAP THE CENTER TO FIRE   /   USE OPENS DOORS");
    }else if(mode==HOME){
        home(now);
    }else if(mode==TEST){
        for(int x=0;x<512;x+=32)box(x,0,1,256,STEEL);
        for(int y=0;y<256;y+=32)box(0,y,512,1,STEEL);
        for(int i=0;i<4;i++){
            int x=(i&1)?466:12,y=(i&2)?210:12;
            box(x,y,34,34,targets&(1<<i)?MINT:AMBER);
            box(x+6,y+6,22,22,NAVY);
        }
        centered(256,38,2,ICE,"TAP ALL FOUR CORNERS");
        snprintf(b,sizeof b,"%02d FPS   %d MIB   %d / %d",fps,avail,tx,ty);
        centered(256,94,2,MINT,b);
        box(90,136,332,2,BLUE);box(90+(int)((now/5)%314),132,18,10,MINT);
        button(160,180,192,43,targets==15?"DONE":"BACK",2,targets==15?MINT:BLUE);
    }else centered(256,128,2,ICE,"CHECKING PRINTER STATUS...");
    asked=0;
#ifndef C5_HOST
    happy_show(&app);
#endif
}
static void touch(int x,int y,int pressed){
    int first=pressed&&!down;tx=x;ty=y;down=pressed;
    if(!valid||quitting)return;
    if(!down){release();return;}
    if(first&&((mode==PLAY&&inside(425,0,87,38))||(mode==HOME&&hit(exit_btn)))){finish("back");return;}
    if(mode==HOME){
        if(!first)return;
        int wd=installed[selected];
        int count=wd==1?36:32;
        if((wd==1||wd==2)&&hit(prev_map))mapnum=mapnum==1?count:mapnum-1;
        else if((wd==1||wd==2)&&hit(next_map))mapnum=mapnum%count+1;
        else if(hit(play_btn)&&nwad)request_play=1;
        else if(hit(test_btn)){mode=TEST;targets=0;}
        else if(nwad==2&&installed[0]==1&&installed[1]==2&&(hit(tab1)||hit(tab2))){
            int new_phase=hit(tab2);
            if(new_phase!=selected){selected=new_phase;mapnum=1;}
        }else if(hit(tab2)&&nwad>1){selected=(selected+1)%nwad;mapnum=1;}
    }else if(mode==TEST){
        if(first&&inside(160,180,192,43)){mode=HOME;return;}
        if((x<60||x>=452)&&(y<60||y>=196))targets|=1<<((x>=452)+2*(y>=196));
    }else if(mode==PLAY){
        release();
        if(x<94&&y>=74&&y<232){
            key(KEY_UPARROW,y<=136);key(KEY_DOWNARROW,y>=177);
            key(KEY_LEFTARROW,x<43&&y>104&&y<205);
            key(KEY_RIGHTARROW,x>51&&y>104&&y<205);
        }else if(inside(425,43,82,37))key(KEY_USE,1);
        else if(inside(425,173,82,55)||inside(96,28,320,200))key(KEY_FIRE,1);
        else if(first&&inside(425,128,82,39)){auto_fire=!auto_fire;key(KEY_FIRE,auto_fire);}
        else if(first&&inside(5,33,84,35))key(KEY_TAB,1);
        else if(first&&inside(425,85,82,37)){
            // Skip unowned weapons. The engine handles the paired slots.
            static const int slots[9]={1,2,3,4,5,6,7,1,3};
            player_t *p=&players[0];
            for(int j=1;j<=9;j++){
                int weapon=((unsigned)p->readyweapon+j)%9;
                if(p->weaponowned[weapon]){key('0'+slots[weapon],1);break;}
            }
        }
    }
}
#ifndef C5_HOST
static void pump(int ms){
    happy_event e;
    heartbeat();
    int rc=happy_next(&app,&e,ms);
    if(rc<0)_exit(0);
    if(rc==0)return;
    if(app.printing||!app.open||e.kind==HAPPY_CLOSE){finish("busy");return;}
    switch(e.kind){
        case HAPPY_DRAW:asked=1;break;
        case HAPPY_TOUCH:touch(e.x,e.y,e.down);break;
        case HAPPY_MESSAGE:if(e.json)accept((uint32_t)happy_int_(e.json,"ok"));break;
        default:break;
    }
}
#endif
void DG_Init(void){}
void DG_SetWindowTitle(const char *s){(void)s;}
uint32_t DG_GetTicksMs(void){return tick();}
void DG_SleepMs(uint32_t ms){
#ifdef C5_HOST
    virtual_time+=ms;
#else
    uint32_t start=tick();
    do {pump(ms>5?5:(int)ms);}while(tick()-start<ms);
#endif
}
void DG_DrawFrame(void){
    if(gamestate==GS_LEVEL){
        player_t *p=&players[0];score=p->killcount;health=p->health;targets=totalkills;
        static const int ammo[]={-1,am_clip,am_shell,am_clip,am_misl,am_cell,am_cell,-1,am_shell};
        int slot=(unsigned)p->readyweapon<9?ammo[p->readyweapon]:-1;
        rounds=slot<0?0:p->ammo[slot];
    }
    if(asked)draw();
}
static void start_level(void){
    static char episode[10],map[10];
    int first=installed[selected]==1;
    snprintf(episode,sizeof episode,"%d",first?((mapnum-1)/9+1):mapnum);
    snprintf(map,sizeof map,"%d",first?((mapnum-1)%9+1):1);
    char *argv[]={"c5p","-iwad",wads[installed[selected]],"-warp",episode,map,"-skill","1",
                  "-nosound","-nomusic","-nogui","-novert","-config","./c5p.cfg",NULL};
    mode=PLAY;request_play=0;targets=score=0;
    screenblocks=11;
    // The engine stores argv; point it at permanent storage.
    static char *args[sizeof argv/sizeof *argv];memcpy(args,argv,sizeof argv);
    doomgeneric_Create((int)(sizeof args/sizeof *args)-1,args);
}
static void run_frame(void){
    if(request_play){start_level();return;}
    if(mode==PLAY)doomgeneric_Tick();
    if(asked)draw();
}
#ifdef C5_HOST
#include "test_host.h"
#else
int main(void){
    if(happy_connect(&app)||!app.pixels||app.width!=W||app.height!=H)return 1;
    if(!app.open||app.printing){finish("busy");return 0;}
    fb=app.pixels;fps_base=tick();token=tick()%10000000;
    find_wads();
    while(!quitting){
        pump(70);
        if(asked)run_frame();
    }
    return 0;
}
#endif
