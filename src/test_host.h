#undef NDEBUG
#include <assert.h>
static void save(const char *s){
    char path[1024];snprintf(path,sizeof path,"%s/%s.rgba",getenv("TEST_OUT"),s);
    FILE *out=fopen(path,"wb");if(!out)exit(30);
    fwrite(host_pixels,4,W*H,out);fclose(out);
}
static void step(int n){
    while(n--){
        virtual_time+=40;heartbeat();
        if(pending)accept(token);
        asked=1;run_frame();
    }
}
static void tap(int x,int y){
    touch(x,y,1);touch(x,y,0);
}
int main(int argc,char **argv){
    setbuf(stdout,NULL);setbuf(stderr,NULL);
    avail=120;fb=host_pixels;
    heartbeat();accept(token+1);assert(!valid);
    virtual_time+=2501;heartbeat();assert(quitting);
    quitting=pending=valid=0;avail=46;heartbeat();assert(quitting);
    quitting=0;avail=120;
    find_wads();assert(nwad==2&&installed[0]==1&&installed[1]==2);
    step(3);save("inicio");
    if(argc>1){
        int phase=atoi(argv[1]);
        assert(nwad==2&&phase>=1&&phase<=2);
        if(phase==2)tap(236,112);
        assert(installed[selected]==phase);
        int m=argc>2?atoi(argv[2]):1;
        for(int i=1;i<m;i++)tap(293,160);
        assert(mapnum==m);
        step(1);tap(112,211);step(36);
        printf("Phase %d E%d/M%d: life=%d targets=%d shots=%d\n",phase,gameepisode,gamemap,health,targets,rounds);
        assert(gamestate==GS_LEVEL&&mode==PLAY&&players[0].mo);
        if(m==1){
            save(phase==1?"fase1":"fase2");
            tap(470,193);step(18);
            assert(rounds<50);
            touch(43,94,1);step(13);touch(43,94,0);
            tap(471,63);step(8);
            tap(471,103);step(8);
            tap(459,18);assert(quitting);
        }
        puts("PASS: level loaded");
        return 0;
    }
    tap(32,157);assert(mapnum==36);step(1);
    tap(292,161);assert(mapnum==1);
    tap(224,111);assert(installed[selected]==2&&mapnum==1);step(2);save("phase2");
    tap(32,157);assert(mapnum==32);step(1);
    tap(292,161);assert(mapnum==1);tap(292,161);assert(mapnum==2);
    tap(233,114);assert(mapnum==2);
    tap(77,112);assert(installed[selected]==1&&mapnum==1);
    tap(266,210);assert(mode==TEST);
    tap(18,18);tap(476,16);tap(20,236);tap(478,239);step(30);
    assert(targets==15);save("prueba");
    tap(211,203);assert(mode==HOME);tap(56,201);assert(request_play);
    step(30);assert(targets>0&&mode==PLAY);
    touch(471,186,1);step(26);touch(471,186,0);
    assert(rounds<50);
    int oldx=players[0].mo->x,oldy=players[0].mo->y;
    touch(43,95,1);step(9);touch(43,95,0);
    assert(oldx!=players[0].mo->x||oldy!=players[0].mo->y);
    tap(471,146);assert(auto_fire);step(5);
    tap(472,149);assert(!auto_fire);step(3);
    tap(42,46);step(6);save("mapa");tap(42,46);step(4);
    tap(469,97);step(6);
    tap(459,18);assert(quitting);
    puts("PASS: checks, phase tabs, wrap, touch test, shooting, movement, auto, map, weapon, exit");
    return 0;
}
