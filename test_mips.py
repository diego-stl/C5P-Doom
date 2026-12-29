"""MIPS little-endian integration test for c5p-mips. Fake HappyScreen, files and time.
Only executes the local build. No network passthrough or printer access.
"""
from build import UI,TMP
import io,json,sys,struct
TMP.mkdir(exist_ok=True)
from unicorn import Uc,UC_ARCH_MIPS,UC_MODE_MIPS32,UC_MODE_LITTLE_ENDIAN,UC_HOOK_INTR,UC_HOOK_BLOCK
from unicorn.mips_const import *

def pack(f,*v):return struct.pack('<'+f,*v)
def test(which=1, scenario='print',map_number=1):
    uc=Uc(UC_ARCH_MIPS,UC_MODE_MIPS32|UC_MODE_LITTLE_ENDIAN)
    uc.ctl_set_cpu_model(UC_CPU_MIPS32_24KF)
    rd=uc.mem_read;wr=uc.mem_write
    reg=uc.reg_read;setr=uc.reg_write
    def cstr(addr):return bytes(rd(addr,256)).split(b'\0',1)[0].decode('ascii')
    code=(UI/'c5p-mips').read_bytes()
    uc.mem_map(0x10000,0x3800000)
    uc.mem_map(0x70000000,0x1000000)
    for i in range(struct.unpack_from('<H',code,44)[0]):
        kind,off,va,_,size,_,_,_=struct.unpack_from('<8I',code,52+i*32)
        if kind==1:wr(va,code[off:off+size])
    stack=0x70ff0000;setr(UC_MIPS_REG_SP,stack)
    setr(UC_MIPS_REG_CP0_STATUS,reg(UC_MIPS_REG_CP0_STATUS)|(1<<29))
    wr(stack+512,b'c5p-mips\x00')
    argv=[1,stack+512,0,0,3,0x10034,4,32,5,10,6,4096,9,235072,23,0,25,stack+1024,0,0]
    wr(stack,pack('I'*len(argv),*argv))
    files={f.name:f.read_bytes() for f in UI.glob('*.wad')}
    files['/proc/meminfo']=b'MemTotal: 228128 kB\nMemAvailable: 120000 kB\n'
    handles={};channels=bytearray();output=bytearray();notes=bytearray()
    def event(kind,**kw):
        channels.extend((json.dumps(dict(kw,e=kind),sort_keys=True,separators=(',',':'))+'\n').encode())
    def tap(x,y):
        for pressed in (True,False):event('touch',x=x,y=y,down=pressed)
    event('start',width=512,height=256,printing=scenario=='busy',open=True,api=1,data='/none')
    event('draw')
    pic=0;clock=2000;frames=0;checks=0;end=None;heap=0x300000;brk=0x200000
    def send(fd,buf):
        nonlocal clock,frames,checks
        if fd in (1,2):notes.extend(buf);return len(buf)
        if fd!=3:raise RuntimeError('Unknown output',fd)
        output.extend(buf)
        while b'\n' in output:
            cut=output.index(10);op=json.loads(output[:cut]);del output[:cut+1]
            if op['op']=='message':
                value=op['value']
                if 'check' in value:
                    checks+=1
                    if scenario!='timeout' or checks==1:event('message',value={'ok':value['check']})
                elif value.get('exit'):notes.extend(value['reason'].encode())
            elif op['op']=='show':
                frames+=1;clock+=40
                if frames==4 and scenario!='timeout':
                    if map_number==1 and which==1:(TMP/"mips-home.rgba").write_bytes(rd(pic,512*256*4))
                    if which==2:tap(236,112)
                    for _ in range(1,map_number):tap(293,160)
                    tap(123,215)
                if frames==46 and scenario!='timeout':
                    from hashlib import sha256
                    out=rd(pic,512*256*4)
                    pixels=b''.join(out[4*(y*512+96):4*(y*512+416)] for y in range(28,228))
                    assert len(set(pixels))>20,"Empty frame"
                    if map_number==1:(TMP/f'mips-{which}.rgba').write_bytes(out)
                    report.update(frame=sha256(pixels).hexdigest(),mapped_kib=(heap-0x300000)//1024)
                    event('touch',x=467,y=192,down=True)
                if frames==60:event('touch',x=467,y=192,down=False)
                if frames==69:
                    if scenario=='print':event('print',value=True)
                    elif scenario=='close':event('close')
                    elif scenario=='back':tap(471,14)
                if frames>200:raise RuntimeError('Termination not observed')
                event('draw')
        return len(buf)
    def read(fd,addr,n):
        if fd==3:
            out=bytes(channels[:n]);del channels[:n]
        else:out=handles[fd].read(n)
        if out:wr(addr,out)
        return len(out)
    def syscall(u,intno,data):
        nonlocal heap,clock,pic,end,brk
        if intno!=17:raise RuntimeError('MIPS exception',intno,hex(reg(UC_MIPS_REG_PC)))
        n=reg(UC_MIPS_REG_V0)
        a,b,c,d=[reg(i) for i in range(UC_MIPS_REG_A0,UC_MIPS_REG_A0+4)]
        e,f=struct.unpack('<2I',rd(reg(UC_MIPS_REG_SP)+16,8))
        if '--trace' in sys.argv:print(n,hex(a),hex(b),hex(c),flush=True)
        res=0
        if n==4283:setr(UC_MIPS_REG_CP0_USERLOCAL,a)
        elif n in (4020,4252):res=17
        elif n in (4194,4195,4125,4218,4091,4024,4047,4049,4050,4220):pass
        elif n in (4001,4246):end=a;uc.emu_stop()
        elif n==4054:res=-25
        elif n==4045:
            if a:brk=a
            res=brk
        elif n==4210:
            res=heap
            heap+=(b+4095)&~4095
            if e==4:pic=res
            elif e!=0xffffffff:raise RuntimeError('unexpected mapping',e)
        elif n in (4403,4263):
            wr(b,pack('qq' if n==4403 else 'ii',clock//1000,(clock%1000)*1000000))
        elif n==4366:res=-89 # ENOSYS on MIPS, musl falls back to stat64
        elif n in (4213,4215,4293):
            if n==4215:sz=handles[a].getbuffer().nbytes
            else:
                path=cstr(a if n==4213 else b)
                sz=len(files[path]) if path in files else None
            if sz is None:res=-2
            else:
                at=b if n!=4293 else c
                wr(at,bytes(104));wr(at+24,pack('I',0o100644));wr(at+56,pack('q',sz))
        elif n==4039:
            assert cstr(a) in ('','.','./'),cstr(a)
            res=-2
        elif n==4033:res=0 if cstr(a) in files else -2
        elif n in (4005,4288):
            path=cstr(a if n==4005 else b)
            if path in files:
                res=next(t for t in range(5,55) if t not in handles)
                handles[res]=io.BytesIO(files[path])
            else:res=-2
        elif n==4006:handles.pop(a,None)
        elif n==4140:
            pos=(b<<32)|c
            if pos>>63:pos-=1<<64
            wr(d,pack('q',handles[a].seek(pos,e)))
        elif n==4188:
            if not channels:clock+=min(100,c)
            wr(a+6,pack('H',1 if channels else 0))
            res=int(bool(channels))
        elif n==4003:res=read(a,b,c)
        elif n==4004:res=send(a,bytes(rd(b,c)))
        elif n in (4145,4146):
            for i in range(c):
                x,y=struct.unpack('<II',rd(b+8*i,8))
                if y:
                    t=read(a,x,y) if n==4145 else send(a,bytes(rd(x,y)))
                    res+=t
                    if t<y:break
        else:raise RuntimeError('Unexpected call',n,a,b,c,d)
        setr(UC_MIPS_REG_V0,abs(res));setr(UC_MIPS_REG_A3,int(res<0))
    uc.hook_add(UC_HOOK_INTR,syscall)
    report={'phase':which,'map':map_number,'scenario':scenario}
    import collections
    last=collections.deque(maxlen=12)
    if '--detail' in sys.argv:
        uc.hook_add(UC_HOOK_BLOCK,lambda u,a,s,d:last.append((hex(a),hex(reg(UC_MIPS_REG_SP)),hex(reg(UC_MIPS_REG_RA)))))
    try:
        # Limit instructions as well as time: use bounded translation on Windows.
        uc.emu_start(struct.unpack_from('<I',code,24)[0],0,timeout=40_000_000,count=800_000_000)
        assert end==0 and frames<200,(end,frames,checks)
        if scenario in ('print','close','back'):
            assert frames==69 and checks>=2 and 'frame' in report,(frames,checks)
        if scenario=='busy':assert frames==checks==0
        if scenario=='timeout':assert b'timeout' in notes
        print('PASS MIPS',which,map_number,scenario,frames,'draw calls',checks,'queries',flush=True)
        return report
    except Exception:
        print('Failure at',hex(reg(UC_MIPS_REG_PC)),frames,bytes(notes[-120:]),last)
        raise

def level(item):
    return test(*item)

if __name__=='__main__':
    if '--all' in sys.argv:
        from concurrent.futures import ProcessPoolExecutor
        from build import REL
        REL.mkdir(exist_ok=True)
        tasks=[(phase,'print' if idx%2 else 'close',idx)
            for phase,total in ((1,36),(2,32)) for idx in range(1,total+1)]
        with ProcessPoolExecutor(max_workers=2) as pool:rows=list(pool.map(level,tasks))
        (REL/'mips.json').write_text(json.dumps(rows,indent=2))
        print('MIPS:',len(rows),'maps,',len(set(r['frame'] for r in rows)),'distinct frames')
    else:
        for item in [(1,'busy'),(1,'timeout'),(1,'print'),(2,'close'),(1,'back')]:test(*item)
