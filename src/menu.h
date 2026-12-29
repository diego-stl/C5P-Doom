// SPDX-License-Identifier: GPL-3.0-or-later
// Art and level titles are the indexed patches from the two supplied Freedoom IWADs.
#include "menu_data.h"

typedef struct { int x,y,w,h; } area;
static const area tab1={16,93,146,39},tab2={168,93,146,39};
static const area prev_map={16,138,46,49},next_map={268,138,46,49};
static const area play_btn={16,195,175,47},test_btn={197,195,117,47},exit_btn={428,9,74,32};
static int hit(area a){return inside(a.x,a.y,a.w,a.h);}
static uint32_t mix_rgb(uint32_t a,uint32_t b,int t){
    unsigned inv=256-t;
    return ((((a&0xff00ff)*inv+(b&0xff00ff)*t)>>8)&0xff00ff) |
           ((((a&0x00ff00)*inv+(b&0x00ff00)*t)>>8)&0x00ff00);
}
static unsigned short le16(const unsigned char *p){return p[0]+256u*p[1];}
static void sprite(const unsigned char *p,int x,int y,int w,int h,int shadow){
    // Only build-time validated, immutable patches. Integer sampling keeps sharp pixels.
    int sw=le16(p),sh=le16(p+2);
    for(int i=0;i<w;i++){
        const unsigned char *q=p+8+4*(i*sw/w);
        const unsigned char *s=p+le16(q)+(le16(q+2)<<16);
        while(*s!=255){
            int start=s[0],count=s[1];
            for(int k=0;k<count;k++){
                int top=y+(start+k)*h/sh,end=y+(start+k+1)*h/sh;
                const unsigned char *c=pal+s[3+k]*3;
                uint32_t color=shadow?0x100606:((c[0]<<16)|(c[1]<<8)|c[2]);
                for(int j=top;j<end;j++)if((unsigned)j<H&&(unsigned)(x+i)<W)fb[j*W+x+i]=color;
            }
            s+=4+count;
        }
    }
}
static void centered(int cx,int cy,int size,uint32_t color,const char *s){
    int x=cx-((int)strlen(s)*6-1)*size/2,y=cy-7*size/2;
    label(x+1,y+2,size,0x120a08,s);label(x,y,size,color,s);
}
static void bolt(int x,int y){
    box(x,y,4,5,0x120e0c);box(x,y,4,3,0x96867a);box(x,y+1,4,1,0x2d2725);
}
enum { GUNMETAL, LIT, RED };
static void plate(area a,int style){
    int x=a.x,y=a.y,w=a.w,h=a.h,pressed=down&&hit(a);
    uint32_t hi=style==RED?0xffb051:style==LIT?0xfcb04a:0x968d82;
    uint32_t top=style==RED?0xe03912:style==LIT?0x804021:0x504b49;
    uint32_t bottom=style==RED?0x750a04:style==LIT?0x321609:0x211e21;
    box(x-1,y-1,w+2,h+4,0x080506);
    box(x,y,w,h,pressed?hi:0x201311);
    box(x+1,y,w-2,2,hi);box(x,y+1,2,h-2,mix_rgb(hi,top,128));
    box(x+w-2,y+1,2,h-2,0x35271f);
    for(int j=2;j<h-2;j++){
        uint32_t c=mix_rgb(top,bottom,pressed?205:256*j/h);
        if((j%3)==0)c=mix_rgb(c,0,20);
        box(x+2,y+j,w-4,1,c);
    }
    box(x+2,y+h-3,w-4,1,mix_rgb(hi,bottom,182));
}
static void chevron(area a,int direction){
    plate(a,GUNMETAL);
    int cx=a.x+a.w/2,cy=a.y+a.h/2;
    for(int i=-10;i<=10;i++){
        int start=cx+direction*(5-abs(i))-2;
        box(start+1,cy+i+2,5,1,0x090607);box(start,cy+i,5,1,0xffcc74);
    }
}
static uint32_t scene[W*H];
static void backdrop(int phase){
    // Keep the still art out of the per-frame rendering loop.
    uint32_t *out=fb;fb=scene;
    sprite(phase==2?SKY3:RSKY3,0,0,W,H,0);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int v=(x-408)*(x-408)+(y-137)*(y-137);
        int shade=x<300?180-x/4:x<385?(385-x):0;
        if(y>161)shade+=(y-161)*2;
        uint32_t c=fb[y*W+x];
        if(v<15000)c=mix_rgb(c,0xff7314,(15000-v)/95);
        fb[y*W+x]=mix_rgb(c,0x080405,shade>232?232:shade);
    }
    // Backlit refinery and smokestacks along the horizon.
    for(int i=0;i<60;i++){
        int x=i*9,h=12+(i*13+i*i*7)%29;
        box(x,H-h,12,h,0x11090a);
        if(i%4==1){
            box(x+1,H-h-26,5,26,0x11090a);box(x,H-h-28,7,3,0x200d0c);
            box(x+2,H-h-31,2,2,0xed3209);
        }
        if(i%3==1)box(x+3,H-h+5,4,2,0x8d2815);
    }
    if(phase==2){
        sprite(CYBRA1,314,51,192,204,1);sprite(CYBRA1,311,46,192,204,0);
    }else{
        sprite(SKULA1,319,48,184,197,1);sprite(SKULA1,316,44,184,197,0);
    }
    sprite(M_DOOM,17,15,298,72,1);sprite(M_DOOM,15,11,298,72,0);
    fb=out;
}
static void home(uint32_t now){
    static int cached=-1;
    int wd=installed[selected];
    if(cached!=wd){backdrop(wd);cached=wd;}
    memcpy(fb,scene,sizeof scene);
    for(unsigned i=0;i<57;i++){
        int t=(now/(19+i%23)+i*i*19)%253;
        int x=305+(i*67+t/5)%204,y=253-t;
        if(t<28||t>201||x<337||x>474){
            box(x,y,1+i%2,2,0xff510b);box(x,y+1,1,1,0xffc74f);
        }
    }
    plate(exit_btn,GUNMETAL);centered(465,25,2,0xffe5c2,"EXIT");
    if(nwad==2&&installed[0]==1&&installed[1]==2){
        for(int i=0;i<2;i++){
            area a=i?tab2:tab1;
            int on=selected==i;
            plate(a,on?LIT:GUNMETAL);
            if(on){
                box(a.x+3,a.y+3,4,a.h-6,0xff9f22);
                box(a.x+a.w-7,a.y+3,4,a.h-6,0xff9f22);
            }
            centered(a.x+a.w/2,a.y+19,2,on?0xffdf89:0xd8d2c9,i?"PHASE 2":"PHASE 1");
        }
    }else{
        plate(tab1,LIT);centered(89,112,2,0xffde8e,nwad?title(wd):"NO IWAD");
        plate(tab2,GUNMETAL);centered(241,112,2,0xffe5c2,nwad>1?"NEXT IWAD":"-");
    }
    box(63,137,204,52,0x070606);box(65,139,200,47,0x1a1110);
    if(wd==1||wd==2){
        chevron(prev_map,-1);chevron(next_map,1);
        char id[32];snprintf(id,sizeof id,"MAP %02d / %02d",mapnum,wd==1?36:32);
        centered(165,151,2,0xffb452,id);
        const unsigned char *level=map_names[(wd==1?0:36)+mapnum-1];
        int w=le16(level);if(w>194)w=194;
        sprite(level,165-w/2,164,w,16,0);
    }else centered(165,162,2,0xffc675,nwad?wads[wd]:"NO GAME DATA");
    plate(play_btn,RED);
    sprite((now/380)%2?M_SKULL1:M_SKULL2,27,203,32,30,0);
    centered(119,218,4,0xffefb3,nwad?"PLAY":"--");
    bolt(179,203);bolt(179,229);
    plate(test_btn,GUNMETAL);
    centered(255,218,2,0xefe5d6,"TEST");
    bolt(206,216);bolt(300,216);
}
