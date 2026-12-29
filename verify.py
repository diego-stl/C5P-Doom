"""Local tests for the printer interlocks and the release archive. No SSH."""
from build import *
import struct

def test_lua():
    from lupa.luajit21 import LuaRuntime
    lua=LuaRuntime(unpack_returned_tuples=True)
    received,timers=[],[]
    run=lua.execute((VENDOR/'api.lua').read_text('utf8'),received.append,lambda *v:timers.append(v),None,None,None,None)
    def event(e,**kw):
        run(lua.table_from({'e':e,**kw},recursive=True))
    event('start',arch='mips',width=800,height=480,printing=False)
    lua.execute((UI/'main.lua').read_text('utf8'))
    assert [r.kind for r in received]==['page','app','tile']
    page,app,tile=received
    assert set(i.name for i in UI.glob('*.wad'))=={'freedoom1.wad','freedoom2.wad'}
    assert app.props.run=='c5p-mips' and app.props.background is False
    assert app.props.memory==32 and app.props.width==512 and app.props.height==256
    assert not any(x.op=='call' or x.op=='start' for x in received)
    # Anonymized sample of the Creator 5 Pro status response.
    sample=json.loads((ROOT/'tests/idle.json').read_text('utf8'))
    ready=sample['status']
    assert ready['idle_timeout']['state']=='Ready'
    ok={**ready,'idle_timeout':{'state':'Idle'}}
    heaters=['extruder','extruder1','extruder2','extruder3','heater_bed','heater_generic chamber_heater']
    def request():
        event('open',id=page.id)
        event('message',id=app.id,value={'check':7192})
        call=received[-1]
        assert call.op=='call' and call.method=='printer.objects.query'
        assert {k:set(v.values()) for k,v in call.params.objects.items()}=={k:set(v) for k,v in ok.items()}
        return call.id
    def reply(s,good=False,err=None,reason=None):
        j=request();a=len(received)
        event('reply',id=j,result={'status':s},error=err)
        if good:
            assert len(received)==a+1 and received[-1].op=='send' and received[-1].value.ok==7192
        else:
            assert [r.op for r in received[a:a+2]]==['stop','close']
            assert received[-1].op=='notify'
            if reason:assert reason in received[-1].text,received[-1].text
        assert not timers
        event('close',id=page.id)
    reply(ready,True)
    motors=ready['stepper_enable']['steppers']
    for motor in motors:
        reply({**ready,'stepper_enable':{'steppers':{**motors,motor:True}}},reason=motor)
        reply({**ready,'stepper_enable':{'steppers':{k:v for k,v in motors.items() if k!=motor}}},reason=motor)
    for k in ready['motion_report']:
        reply({**ready,'motion_report':{**ready['motion_report'],k:0.1}},reason='Motion')
    reply({**ready,'toolhead':{**ready['toolhead'],'homed_axes':'xyz'}},reason='Axes')
    reply({**ready,'toolhead':{'homed_axes':''}},reason='Missing')
    reply({**ready,'idle_timeout':{'state':'unknown'}},reason='unconfirmed')
    # A transient light command must never acknowledge a pending check.
    busy={**ready,'idle_timeout':{'state':'Printing'}}
    queued={**ready,'toolhead':{**ready['toolhead'],'estimated_print_time':0}}
    for first in (busy,queued):
        for outcome in ('ready','busy','closed','printing'):
            j=request()
            for count in range(4 if outcome=='busy' else 1):
                n=len(received)
                event('reply',id=j,result={'status':first})
                assert len(received)==n and len(timers)==1
                timer,seconds,again=timers.pop()
                assert seconds==0.3 and not again
                if outcome=='closed':event('close',id=page.id)
                event('timer',id=timer)
                if outcome=='closed':
                    assert len(received)==n
                    break
                assert received[-1].op=='call'
                j=received[-1].id
            if outcome=='closed':continue
            last={'ready':ready,'busy':first,'printing':{**busy,'print_stats':{'state':'printing'}}}[outcome]
            event('reply',id=j,result={'status':last})
            if outcome=='ready':
                assert received[-1].op=='send'
                event('message',id=app.id,value={'check':7193})
                event('reply',id=received[-1].id,result={'status':busy})
            assert not timers and received[-3].op=='stop' and received[-1].op=='notify'
            event('close',id=page.id)
    for state in ['standby','complete','cancelled']:
        reply({**ok,'print_stats':{'state':state}},True)
    for state in ['printing','paused','error','???']:
        reply({**ok,'print_stats':{'state':state}})
    for name in ok:
        reply({k:v for k,v in ok.items() if k!=name})
    for h in heaters:reply({**ok,h:{'target':1}},reason='°C')
    for h,k,v in [('manual_probe','is_active',True),('pause_resume','is_paused',True),
                  ('virtual_sdcard','is_active',True),
                  ('webhooks','state','shutdown')]:
        reply({**ok,h:{k:v}})
    reply(None)
    reply(ok,err='lost',reason='Moonraker')
    a=request();event('close',id=page.id)
    b=len(received);event('reply',id=a,result={'status':ok});assert len(received)==b
    event('print',value=True);event('open',id=page.id)
    assert received[-3].op=='stop' and received[-2].op=='close'
    assert not any(r.op in ['gcode','start'] for r in received)
    print('PASS LuaJIT 2.1: C5P Ready, Idle, light timer, 8 motors, 6 heaters, disconnect, stale replies and exit')

def test_archive():
    archive=REL/f'c5p-doom-{VER}.tar.gz'
    assert hashlib.sha256(archive.read_bytes()).hexdigest()==archive.with_suffix('.gz.sha256').read_text().split()[0]
    with tarfile.open(archive,'r:gz') as z:
        assert z.getnames()==['c5p-doom/'+f for f in release_files()]
        for m in z:
            assert m.isreg() and m.name.startswith('c5p-doom/') and '..' not in m.name
            assert m.mode==(0o755 if m.name.endswith('c5p-mips') else 0o644)
            assert z.extractfile(m).read()==(ROOT/m.name.split('/',1)[1]).read_bytes()
    b=(UI/'c5p-mips').read_bytes()
    assert b[:7]==b'\x7fELF\1\1\1' and struct.unpack_from('<HH',b,16)==(2,8)
    at=struct.unpack_from('<I',b,28)[0]
    sz,count=struct.unpack_from('<HH',b,42)
    assert all(struct.unpack_from('<I',b,at+sz*n)[0] not in (2,3) for n in range(count))
    assert not any(a in b for a in [b'/dev/fb',b'/dev/jz_pwm',b'cmd_pwm',b'/dev/input/',b'printer.gcode',b'http://127.0.0.1'])
    print('PASS ELF32 MIPS little-endian static executable, release contents and permissions')


if __name__=='__main__':
    assert VER==json.loads((UI/'plugin.json').read_bytes())['version']
    test_lua()
    test_archive()
