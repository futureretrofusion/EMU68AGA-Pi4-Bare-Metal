#!/usr/bin/env python3
"""R147 host-executed RESET regression.
Extract and compile the ACTUAL aga_machine_reset() body from the build tree,
with host mocks. Verify IRQ=3 on entry is explicitly published to 0 AFTER
the chipset lock is released. Not a Pi4 hardware or complete reset test.
"""
from pathlib import Path
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
src = (repo / "machine/arm/aga_glue.c").read_text()
needle = "void aga_machine_reset(void)\n{"
start = src.index(needle)
first = src.index("{", start)
level = 0
end = -1
for i in range(first, len(src)):
    if src[i] == "{":
        level += 1
    elif src[i] == "}":
        level -= 1
        if level == 0:
            end = i + 1
            break
assert end > start, "cannot extract reset function"
actual = src[start:end]
assert "emu68_set_aga_ipl(0);" in actual, "missing forced IPL publication"
assert actual.index("aga_reset(aga)") < actual.index("unlock()") < actual.index(
    "emu68_set_aga_ipl(0);"
), "reset IPL publication must occur after core reset and lock release"
mock = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
typedef struct {uint16_t regs[12]; int ipl;} aga_t;
static aga_t machine, *aga=&machine;
static int aga_enabled=1, key_ctrl=1, cpu_ipl=3, lock_count;
static int pubs, zero_calls, reset_calls, forget_calls, unlock_calls;
static void check(int ok,const char *why) {
 if(!ok){fprintf(stderr,"FAIL R147 reset: %s\n",why);exit(2);}
}
static void lock(void){check(lock_count==0,"nested lock");lock_count++;}
static void unlock(void){check(lock_count==1,"unlock without lock");lock_count--;unlock_calls++;}
static uint16_t aga_peek_reg(aga_t *a,int r) {
 check(lock_count==1,"register read outside lock");
 check(r>=0x1F2 && r<=0x1FA && ((r&1)==0),"register index bounds");
 return a->regs[(r-0x1F2)>>1];
}
static void aga_custom_wput(aga_t *a,int r,uint16_t v) {
 check(lock_count==1,"register write outside lock");
 a->regs[(r-0x1F2)>>1]=v;
}
static void aga_reset(aga_t *a) {
 check(lock_count==1,"core reset outside lock");
 a->ipl=0; for(int i=0;i<12;i++)a->regs[i]=0;
 reset_calls++;
 /* Intentionally does NOT trigger callback and cpu_ipl remains old 3. */
}
static void fwd_forget(void){check(lock_count==1,"forward reset outside lock");forget_calls++;}
static void emu68_set_aga_ipl(int ipl){
 check(!lock_count,"IPL publication while holding chipset lock");
 check(reset_calls>0&&unlock_calls>0,"IPL publication before core reset/unlock");
 check(ipl==0,"wrong published IPL");
 cpu_ipl=ipl;pubs++;zero_calls++;
}
static void kprintf(const char *fmt,...) {(void)fmt;}
'''
main = r'''
int main(void) {
 for(int i=0;i<12;i++)machine.regs[i]=(uint16_t)(0x2000+i);
 uint16_t ctrl=machine.regs[0],v[4];
 for(int i=0;i<4;i++)v[i]=machine.regs[1+i];
 machine.ipl=3;
 aga_machine_reset();
 check(machine.ipl==0 && cpu_ipl==0,"RESET must not leave stale level-3 IRQ");
 check(pubs==1&&zero_calls==1,"exactly one explicit IPL=0 publication");
 check(lock_count==0&&unlock_calls==1,"core unlocked");
 check(reset_calls==1&&forget_calls==1&&key_ctrl==0,"original reset sequence preserved");
 check(machine.regs[0]==ctrl,"control mode preserved");
 for(int i=0;i<4;i++)check(machine.regs[1+i]==v[i],"register window preserved");
 /* When AGA disabled the reset intentionally doesn't touch the CPU's
    non-AGA interrupt mechanism or virtual chipset. */
 aga_enabled=0; cpu_ipl=5;key_ctrl=1;
 aga_machine_reset();
 check(cpu_ipl==5&&pubs==1&&reset_calls==1,"disabled AGA must be inert");
 printf("PASS R147 reset: actual aga_machine_reset() publishes IPL=0 after unlock; retains control registers; ignores disabled AGA\n");
 return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="pi4-r147-reset-") as td:
    srcfile = Path(td) / "reset_test.c"
    executable = Path(td) / "reset_test"
    srcfile.write_text(mock + "\n" + actual + "\n" + main)
    subprocess.run(
        ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
         str(srcfile), "-o", str(executable)], check=True
    )
    subprocess.run([str(executable)], check=True)
