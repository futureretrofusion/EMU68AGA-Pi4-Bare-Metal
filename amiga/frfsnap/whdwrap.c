/* FRF R157D: adapted directly from AGA-STORM 1.123-1 whdwrap.c.
 * Original lifecycle and WB/Shell launch preserved; no agaboot/sandbox. */
/*
 * whdwrap - AGA-STORMova zamjena za WHDLoad, za installerov AmiKit izbor
 * (agaboot WHDWRAP ga stavi na WHDLoadovo mjesto, a pravi se preimenuje u
 * WHDLoad.real pokraj njega).
 *
 * Emulirani AGA chipset uključuje se za igru s `agaboot SANDBOX AUTO`,
 * normalno iz S:WHDLoad-Startup (WHDLoadov ExecuteStartup). WHDLoad ne čeka
 * tu naredbu - pokreće je u pozadini - i odmah provjeri slaveov chipset. Na
 * AmiKitu (WHDLoad 19.1, Kickstart 3.2, Pi 3) naredba je kasnila sekundama,
 * svaki put: WHDLoad bi već rekao "This game requires AGA chipset" i odradio
 * svoje čišćenje prije nego se sandbox digao, a sandbox bi onda ostao
 * uključen preko desktopa (2026-10-16). Ušao sam ručno u sandbox prije
 * WHDLoada i ista igra je radila.
 *
 * Zato ovaj prvo ulazi u sandbox i čeka ga, pa pokreće pravi WHDLoad s točno
 * istim argumentima - Shellovu argumentnu liniju kroz RunCommand, ikonin
 * Workbench message kako bi ga i sam Workbench predao - i na kraju isključi
 * sandbox kad WHDLoad završi, u slučaju da njegovo čišćenje nije. agaboot
 * SANDBOX AUTO prosuđuje igru prema slaveovima u trenutnom direktoriju, pa
 * se vrti u igrinu draweru.
 *
 * Copyright (C) 2026 Astair86. GPL-2.0-only, kao i ostatak AGA-STORMa.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <string.h>
#include "state_lifecycle.h"

/* po ovome agaboot WHDWRAP razlikuje svoj stand-in od WHDLoada */
static const char version[] __attribute__((used)) = "$VER: WHDLoad-AGA-FRF 1.157.4 (01.12.2026) AGA-PISTORM stand-in for WHDLoad";

extern struct WBStartup *_WBenchMsg;
struct Library *IconBase;

#define REAL     "C:WHDLoad.ori"
#define STACK    16384                        /* najmanje: WHDLoad sam savjetuje 10 KB i više */

/* WHDLoad.real mora biti pravi WHDLoad: zamjena bi se tamo startala zauvijek
   (agaboot WHDWRAP je nikad ne stavlja tamo; ovo je zadnja straža) */
static int real_is_us(void)
{
    static const char mark[] = "AGA-PISTORM stand-in for WHDLoad";
    static char buf[4096];
    BPTR f = Open((STRPTR)REAL, MODE_OLDFILE);
    long got, keep = 0;
    int found = 0;
    if (!f) return 0;
    while (!found && (got = Read(f, buf + keep, sizeof buf - keep)) > 0) {
        long n = keep + got;
        for (long i = 0; i + (long)sizeof mark - 1 <= n && !found; i++)
            if (!memcmp(buf + i, mark, sizeof mark - 1)) found = 1;
        keep = n < (long)sizeof mark ? n : (long)sizeof mark;
        memmove(buf, buf + n - keep, keep);
    }
    Close(f);
    return found;
}

/* Standalone native chipset stays active. No agaboot process or sandbox
 * transition. Same synchronous launch/cleanup as the original wrapper. */
static void step(const char *what){(void)what;}
/* Shellova komandna linija: prva riječ imenuje slave; kad nosi path, igrin
   drawer je onaj koji ga drži */
static BPTR slave_dir(const char *a)
{
    static char w[256];
    int n = 0;
    while (*a == ' ' || *a == '\t') a++;
    if (!strnicmp(a, "SLAVE=", 6)) a += 6;
    if (*a == '"') { a++; while (*a && *a != '"' && n < 255) w[n++] = *a++; }
    else while (*a && *a != ' ' && *a != '\t' && *a != '\n' && n < 255) w[n++] = *a++;
    w[n] = 0;
    if(n<6 || stricmp(w+n-6,".slave"))return 0;
    BPTR l = Lock((STRPTR)w, ACCESS_READ);
    if (!l) return 0;
    BPTR p = ParentDir(l);
    UnLock(l);
    return p;
}

static int from_shell(void)
{
    step("shell");
    if (real_is_us()) { PutStr("WHDLoad: " REAL " is this stand-in - run the AGA-STORM installer again\n"); return 20; }
    BPTR seg = LoadSeg((STRPTR)REAL);
    if (!seg) {
        PutStr("WHDLoad: " REAL " is missing - run the AGA-STORM installer again\n");
        return 20;
    }
    STRPTR args = GetArgStr();
    BPTR dir = slave_dir((const char *)args), old = dir ? CurrentDir(dir) : 0;
    step("auto");
    if(dir)frf_states_entry();
    step("whdload");
    if (dir) CurrentDir(old);                 /* WHDLoad u Shellovom vlastitom: putanje njegovih argumenata su odande */
    struct Process *me = (struct Process *)FindTask(NULL);
    struct CommandLineInterface *cli = (struct CommandLineInterface *)BADDR(me->pr_CLI);
    LONG stack = cli ? cli->cli_DefaultStack * 4 : 0;
    if (stack < STACK) stack = STACK;
    LONG rc = RunCommand(seg, stack, args, strlen((const char *)args));
    step("ended");
    UnLoadSeg(seg);
    /* leave u igrinoj ladici, kao što je entry bio: save stateovi i
       screenshotovi idu u trenutnu (from_icon kaže više) */
    if (dir) old = CurrentDir(dir);
    if(dir)frf_states_leave();
    if (dir) UnLock(CurrentDir(old));
    step("off");
    return (int)rc;
}

/* Start s ikone: pravi WHDLoad dobije vlastiti Workbench message s istim
   argumentima, u vlastitom procesu, kako Workbench starta tool - a ovaj čeka
   njegov odgovor, koji dođe kad završi */
static int from_icon(struct WBStartup *wbs)
{
    step("icon");
    if (real_is_us()) return 20;
    BPTR seg = LoadSeg((STRPTR)REAL);
    if (!seg) return 20;
    LONG n = wbs->sm_NumArgs;
    struct WBArg *wa = wbs->sm_ArgList;
    if(n<1||n>64||!wa){UnLoadSeg(seg);return 20;}
    LONG stack = STACK;
    if ((IconBase = OpenLibrary((STRPTR)"icon.library", 36))) {
        BPTR old = CurrentDir(wa[n > 1 ? 1 : 0].wa_Lock);
        struct DiskObject *d = GetDiskObject(wa[n > 1 ? 1 : 0].wa_Name);
        if (d) { if (d->do_StackSize > stack) stack = d->do_StackSize; FreeDiskObject(d); }
        CurrentDir(old);
        CloseLibrary(IconBase);
    }
    /* igrin drawer: projektov (ikona kojoj je tool WHDLoad) */
    BPTR old = CurrentDir(wa[n > 1 ? 1 : 0].wa_Lock);
    step("auto");
    step("whdload");
    CurrentDir(old);

    struct MsgPort *reply = CreateMsgPort();
    struct WBStartup *m = AllocVec(sizeof *m, MEMF_PUBLIC | MEMF_CLEAR);
    struct WBArg *args = AllocVec(sizeof *args * n, MEMF_PUBLIC | MEMF_CLEAR);
    int ok = reply && m && args;
    for (LONG i = 0; ok && i < n; i++) {
        size_t k = strlen((const char *)wa[i].wa_Name) + 1;
        args[i].wa_Lock = DupLock(wa[i].wa_Lock);
        args[i].wa_Name = AllocVec(k, MEMF_PUBLIC);
        if (wa[i].wa_Lock && !args[i].wa_Lock) ok=0;
        if (args[i].wa_Name) CopyMem(wa[i].wa_Name, args[i].wa_Name, k);
        else ok = 0;
    }
    struct Process *p = NULL;
    if (ok) {
        old=CurrentDir(wa[n > 1 ? 1 : 0].wa_Lock);
        if(n>1 && wa[1].wa_Lock)frf_states_entry();
        CurrentDir(old);
        m->sm_Message.mn_Node.ln_Type = NT_MESSAGE;
        m->sm_Message.mn_ReplyPort = reply;
        m->sm_Message.mn_Length = sizeof *m;
        m->sm_Segment = seg;
        m->sm_NumArgs = n;
        m->sm_ToolWindow = wbs->sm_ToolWindow;
        m->sm_ArgList = args;
        /* PROGDIR: gdje WHDLoad živi, kako Workbench daje tool; projektov
           drawer trenutni; oba locka oslobađa novi proces. I kod oslobađa
           DOS, kad proces stvarno završi: njegov odgovor na poruku ispod
           dolazi dok još vrti zadnje instrukcije u tom kodu, a unload na
           odgovoru je srušio AmiKit pri izlasku iz Bansheeja - privilege
           violation u oslobođenoj memoriji (2026-10-16) */
        p = CreateNewProcTags(NP_Seglist, seg, NP_FreeSeglist, TRUE, NP_StackSize, stack,
                              NP_Name, (ULONG)"WHDLoad", NP_Cli, FALSE,
                              NP_HomeDir, DupLock(GetProgramDir()),
                              NP_CurrentDir, DupLock(wa[n > 1 ? 1 : 0].wa_Lock), TAG_END);
    }
    if (p) {
        m->sm_Process = &p->pr_MsgPort;
        PutMsg(&p->pr_MsgPort, &m->sm_Message);
        WaitPort(reply);                      /* WHDLoad završava */
        GetMsg(reply);
        step("ended");
        Delay(10);                            /* i je: njegovi zadnji koraci, prije nego poruka ode */
    }
    for (LONG i = 0; args && i < n; i++) {
        if (args[i].wa_Lock) UnLock(args[i].wa_Lock);
        if (args[i].wa_Name) FreeVec(args[i].wa_Name);
    }
    if (args) FreeVec(args);
    if (m) FreeVec(m);
    if (reply) DeleteMsgPort(reply);
    if (!p) UnLoadSeg(seg);                   /* startan, DOS ga oslobodi (NP_FreeSeglist) */
    /* leave i u igrinoj ladici: SANDBOX OFF piše svoje save stateove i
       screenshotove u trenutnu, a moja je za ovaj alat Workbenchova - C:.
       U 1.123 je Flinkov state otišao u C:AGA-STORM.state1 i sljedeći entry,
       koji čita igrinu ladicu, našao je slot prazan (A600, čisti 3.2,
       2026-11-24); WHDLoadov vlastiti cleanup radi u igrinoj */
    old = CurrentDir(wa[n > 1 ? 1 : 0].wa_Lock);
    if(n>1 && wa[1].wa_Lock)frf_states_leave();
    CurrentDir(old);
    step("off");
    return p ? 0 : 20;
}

int main(int argc, char **argv)
{
    (void)argv; (void)version;
    return argc ? from_shell() : from_icon(_WBenchMsg);
}
