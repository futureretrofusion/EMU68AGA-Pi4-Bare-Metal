from pathlib import Path
import subprocess
out=Path('/tmp/r157c_lifecycle');out.mkdir(exist_ok=True)
s=Path('machine/arm/aga_glue.c').read_text()
a=s.index('static void snap_auto_end_binding(void)')
b=s.index('static int snap_find_game(',a)
(out/'r157c_lifecycle.inc').write_text(s[a:b])
subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-I',str(out),'-I','machine/arm','tests/test_pi4_r157c_lifecycle.c','-o',str(out/'test')],check=True)
subprocess.run([str(out/'test')],check=True)
