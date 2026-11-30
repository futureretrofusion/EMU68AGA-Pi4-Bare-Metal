from pathlib import Path
import subprocess
out=Path('/tmp/r157b_storage');out.mkdir(exist_ok=True)
src=Path('machine/arm/aga_glue.c').read_text()
a=src.index('static unsigned snap_storage_reason(void)')
b=src.index('int frf_snap_cpu_address',a)
(out/'r157b_guard.inc').write_text(src[a:b])
cmd=['gcc','-std=gnu11','-O2','-DFRF_VIRTUAL_AGA=1','-DFRF_PI4_XHCI_HID=1','-I',str(out),'-I','machine/core/include','-I','machine/core/src','-I','machine/Emu68/src/frf_usb','tests/test_pi4_r157b_storage.c']
cmd += [str(x) for x in sorted(Path('machine/core/src').glob('*.c'))]
cmd += ['-lm','-o',str(out/'test')]
subprocess.run(cmd,check=True)
subprocess.run([str(out/'test')],check=True)
