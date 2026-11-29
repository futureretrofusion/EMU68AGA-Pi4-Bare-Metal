from pathlib import Path
import subprocess,re,os
out=Path('/tmp/r155b_validation');out.mkdir(exist_ok=True)
logs=[]
def run(cmd):
 p=subprocess.run(cmd,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,check=True)
 logs.append('$ '+' '.join(cmd)+'\n'+p.stdout)
 print(p.stdout.strip())
for f in ['test_pi4_r151a_pack.c','test_pi4_r151b_snap_ranges.c','test_pi4_r151c_pause.c','test_pi4_r151d_discover.c','test_pi4_r151d_slots.c','test_pi4_r152c_readiness.c','test_pi4_r155a_lay3.c','test_pi4_r155b_disk_restore.c','test_pi4_r154b_pairing.c']:
 exe=str(out/f[:-2])
 cmd=['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-pthread','tests/'+f,'-o',exe]
 run(cmd);run([exe])
core=['gcc','-std=gnu11','-O2','-I','machine/core/include','-I','machine/core/src']
sources=[str(f) for f in sorted(Path('machine/core/src').glob('*.c'))]
for f in ['test_pi4_r151a_core_state.c','test_pi4_r152a_live_roundtrip.c','test_pi4_r152b_chip_guard.c']:
 exe=str(out/f[:-2]);run(core+['tests/'+f]+sources+['-lm','-o',exe]);run([exe])
m=Path('build-r142-rdb-rw-optin/Emu68.map').read_text()
assert 'LOAD CMakeFiles/Emu68.elf.dir/src/pistorm/frf_no_bus.c.obj' in m
for f in ['src/pistorm/ps_classic_protocol.c.obj','src/pistorm/ps_protocol.c.obj','src/pistorm/cpld.c.obj','src/pistorm/libxsvf/','arm/aga_rgbout.c.obj']:
 assert f not in m,f
assert 'arm/aga_rgbout_virtual.c.obj' in m
objdump=os.environ.get('FRF_OBJDUMP','aarch64_be-none-linux-gnu-objdump')
for fn in ['MainLoop','boot','do_reset','SYSReadValFromAddr','SYSWriteValToAddr']:
 d=subprocess.check_output([objdump,'-d','--disassemble='+fn,'build-r142-rdb-rw-optin/Emu68.elf'],text=True)
 assert '<'+fn+'>:' in d
 assert not re.search(r'\b(?:bl|b)\s+[0-9a-f]+ <ps_(?:read|write|bus|pulse|setup|send|memtest|buptest)',d),fn
 print('PASS: no physical bus calls in '+fn)
 logs.append('PASS: no physical bus calls in '+fn)
print('PASS: link map excludes physical PiStorm protocol/CPLD/XSVF/RGB backend')
logs.append('PASS: link map excludes physical PiStorm protocol/CPLD/XSVF/RGB backend')
(out/'verification.txt').write_text('\n'.join(logs)+'\n')
