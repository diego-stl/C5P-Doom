"""Compile with Zig 0.13.0, without installing anything on the printer."""
import hashlib, json, os, re, shutil, struct, subprocess, sys, tarfile, gzip
from pathlib import Path

ROOT=Path(__file__).resolve().parent
TMP=ROOT/'.build'
SRC=ROOT/'src'
UI=ROOT/'happyscreen'
REL=ROOT/'dist'
VENDOR=ROOT/'vendor'
VER=json.loads((ROOT/'opencreator-plugin.json').read_bytes())['version']
ZIG=shutil.which(os.environ.get('ZIG','zig'))
os.environ['ZIG_GLOBAL_CACHE_DIR']=str(TMP/'zig-global')
os.environ['ZIG_LOCAL_CACHE_DIR']=str(TMP/'zig-cache')

def cc(kind):
    if not ZIG:raise SystemExit('Install Zig 0.13.0 or set ZIG to its executable path.')
    host=kind=='pc'
    target='x86_64-windows-gnu' if host else 'mipsel-linux-musl'
    return [str(ZIG),'cc','-target',target]+([] if kind!='mips' else ['-mcpu=mips32r2'])+[
        '-std=gnu99','-Os','-fno-strict-aliasing','-fwrapv','-ffunction-sections','-fdata-sections','-D_DEFAULT_SOURCE',
        '-DNORMALUNIX','-DDOOMGENERIC_RESX=320','-DDOOMGENERIC_RESY=200','-I'+str(VENDOR/'doomgeneric'),'-I'+str(VENDOR),'-I'+str(SRC),
        '-I'+str(TMP)]+(['-DC5_HOST'] if host else ['-DLINUX'])

def lib(kind):
    # Keep upstream untouched. A private build copy removes audio loading and
    # disables external GUI error handling, configuration writes and popups.
    dg=VENDOR/'doomgeneric'
    work=TMP/('engine-'+kind)
    work.mkdir(exist_ok=True)
    files=re.search(r'^SRC_DOOM\s*=\s*(.*)$',(dg/'Makefile').read_text(),re.M)[1].split()
    names=[f[:-2]+'.c' for f in files if not f.startswith(('doomgeneric_','i_sdl','i_allegro'))]
    for name in names:
        text=(dg/name).read_bytes()
        if name=='s_sound.c':
            text=re.sub(rb'(\nvoid S_(?:ChangeMusic|StartSound)\s*\([^)]*\)\s*\{)',rb'\1\n    return; /* Silent native adapter */',text)
        if name=='i_system.c':
            text=text.replace(b'if (exit_gui_popup && !I_ConsoleStdout())',b'if (0)')
        if name=='d_main.c':
            text=text.replace(b'I_AtExit(M_SaveDefaults, false);',b'/* No changes to defaults. */')
        if name=='m_config.c':
            text=text.replace(b'result[0] = \'.\';',b'result[0] = 0;')
        dest=work/name
        if not dest.exists() or dest.read_bytes()!=text:dest.write_bytes(text)
    print('Compiling DoomGeneric',kind,flush=True)
    import concurrent.futures
    def compile1(name):
        obj=work/(name[:-2]+'.o')
        subprocess.run(cc(kind)+['-w','-c',name,'-o',obj.name],cwd=work,check=True)
        return obj.name
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool: objs=list(pool.map(compile1,names))
    subprocess.run([str(ZIG),'ar','rcs','engine.a',*objs],cwd=work,check=True)
    return work/'engine.a'

def menu_data():
    # Embed only the needed graphics from the two bundled IWADs. The MIPS program
    # never parses untrusted menu patches or opens the engine to draw the menu.
    def wad(phase,checksum):
        data=(UI/f'freedoom{phase}.wad').read_bytes()
        if hashlib.sha256(data).hexdigest()!=checksum:raise ValueError('Expected Freedoom 0.11.3')
        _,count,table=struct.unpack_from('<4sII',data)
        result={}
        for i in range(count):
            pos,size,key=struct.unpack_from('<II8s',data,table+16*i)
            result[key.rstrip(b'\0').decode('ascii')]=data[pos:pos+size]
        return result
    a=wad(1,'bc5739e88b20788845ce82ac0041effdecb4583ddbcdb05b9f899363eaa69892')
    b=wad(2,'d91080adcdaa14f46977887c044a1213bea92d19d73a87be58ec5c354c2d5962')
    assert a['PLAYPAL'][:768]==b['PLAYPAL'][:768]
    out=['static const unsigned char pal[] = {'+','.join(map(str,a['PLAYPAL'][:768]))+'};']
    def patch(wad,key):
        raw=wad[key]
        w,h=struct.unpack_from('<HH',raw)
        assert 0<w<=320 and 0<h<=200
        for x in range(w):
            at=struct.unpack_from('<I',raw,8+4*x)[0]
            while raw[at]!=255:
                assert raw[at]+raw[at+1]<=h
                at+=raw[at+1]+4
        out.append('static const unsigned char '+key+'[] = {')
        out.extend(','.join(map(str,raw[i:i+48]))+',' for i in range(0,len(raw),48))
        out.append('};')
    for key in ['M_DOOM','M_SKULL1','M_SKULL2','SKY3','SKULA1','CYBRA1']:patch(a,key)
    patch(b,'RSKY3')
    names=[f'WILV{m//9}{m%9}' for m in range(36)] + [f'CWILV{m:02d}' for m in range(32)]
    for m,key in enumerate(names):patch(a if m<36 else b,key)
    out.append('static const unsigned char *const map_names[] = {'+','.join(names)+'};')
    (TMP/'menu_data.h').write_text('\n'.join(out)+'\n',encoding='ascii')

def build(kind):
    TMP.mkdir(exist_ok=True)
    menu_data()
    archive=lib(kind)
    output=TMP/'test.exe' if kind=='pc' else UI/'c5p-mips'
    args=cc(kind)+['-Wall','-Wextra','-Werror','-s','-static','-o',str(output),str(SRC/'main.c'),str(archive),'-lm']
    if kind=='pc':args+=['-luser32','-lshell32']
    subprocess.run(args,cwd=TMP,check=True)
    print(output,output.stat().st_size)

def release_files():
    # Explicit allowlist. Do not include a private WAD, cache, logs, settings or Git data.
    roots=['README.md','LICENSE','NOTICE.md','build.py','test_mips.py','test_maps.py',
           'verify.py','requirements-test.txt','opencreator-plugin.json',
           'happyscreen/c5p-mips','happyscreen/main.lua','happyscreen/plugin.json',
           'happyscreen/freedoom1.wad','happyscreen/freedoom2.wad',
           'vendor/Freedoom-COPYING.adoc','vendor/Freedoom-CREDITS','vendor/api.lua',
           'vendor/happyapp.h','vendor/LICENSE','vendor/COPYING-HappyScreen',
           'vendor/musl-COPYRIGHT','vendor/Zig-LICENSE','vendor/doomgeneric/Makefile',
           'docs/menu.png','docs/phase-2.png','docs/touch-test.png',
           'docs/game.png','docs/game-2.png','tests/idle.json']
    for pattern in ('src/*.c','src/*.h','vendor/doomgeneric/*.c','vendor/doomgeneric/*.h'):
        roots.extend(p.relative_to(ROOT).as_posix() for p in ROOT.glob(pattern))
    return sorted(roots)

def pack():
    REL.mkdir(exist_ok=True)
    out=REL/f'c5p-doom-{VER}.tar.gz'
    with out.open('wb') as file, gzip.GzipFile(filename='',mode='wb',fileobj=file,mtime=0) as gz:
        with tarfile.open(fileobj=gz,mode='w',format=tarfile.USTAR_FORMAT) as tar:
            for rel in release_files():
                src=ROOT/rel
                if src.is_symlink() or not src.is_file():raise ValueError(rel)
                inf=tarfile.TarInfo('c5p-doom/'+rel)
                inf.mode=0o755 if rel=='happyscreen/c5p-mips' else 0o644
                inf.size=src.stat().st_size
                with src.open('rb') as content:tar.addfile(inf,content)
    digest=hashlib.sha256(out.read_bytes()).hexdigest()
    out.with_suffix('.gz.sha256').write_text(digest+'  '+out.name+'\n',encoding='ascii',newline='\n')
    print(out,digest)

if __name__=='__main__':
    for what in sys.argv[1:] or ['mips','pack']:
        if what=='pack':pack()
        elif what in ('mips','pc'):build(what)
        else:raise SystemExit('Use build.py [pc] [mips] [pack]')
