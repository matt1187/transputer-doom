/* DG_TRANS.C - doomgeneric-Plattformschicht fuer den Transputer (Hema-Karte).
   Version 1, 2026-11-23. V3: Zeitbasis unabhaengig von DG_Init.
   V6, 2026-11-24:
     - -lowres: DG_DrawFrame8 bekommt "halfrows". Diese oberen Zeilen werden
       nur mit jedem zweiten Pixel gesendet (Doom rechnet im Low-Detail-Modus
       ohnehin Pixelpaare), DOOMHOST verdoppelt sie. Spart bis zur Haelfte
       der Bytes auf dem Link. Wechsel wird mit DGC_MODE angekuendigt.
     - -ttimer: Zeitmessung mit dem Transputer-Timer. Getrennt gezaehlt:
       Link-Zeit fuer Bilder, uebrige Link-Zeit (Tasten, Palette), Packen
       und Pruefsummen, Warten (DG_SleepMs). Der Rest ist Rechenzeit des T414
       (Spiellogik + Rendern). Ausgabe beim Beenden (DG_Done) auf den
       Bildschirm und in die Datei TTIMER.TXT.
   V7, 2026-11-24 (nach -ttimer-Messung des Nutzers):
     - Gemessen: "Packen+Pruefsummen" kostete 540-580 ms pro Bild, mehr als
       der Link selbst (120-190 ms). Ursache: die rotierende Pruefsumme lief
       Byte fuer Byte, und Schieben kostet beim T414 n+2 Takte (sum>>27 =
       29 Takte je Byte). Jetzt: Vergleich Wort fuer Wort mit einer Kopie
       des zuletzt gesendeten Bildes (prevbuf), ohne Schieben; geaenderte
       Bloecke werden in die Kopie uebernommen und gesendet.
     - -lowres-Packen ebenfalls wortweise (4 Pixel je Schreibzugriff).
     - Bildpuffer werden als int-Felder angelegt (4-Byte-Ausrichtung, noetig
       fuer Wortzugriffe auf dem T414).
   V8, 2026-11-24: -tprof = Stichproben-Profiler. Ein Prozess mit hoher
       Prioritaet wacht etwa jede Millisekunde auf. Dabei unterbricht er
       Doom (niedrige Prioritaet); der T414 legt dessen Register an festen
       Adressen ab (Iptr = 0x80000030, Wdesc 0x8000002C, A/B 0x80000034/38).
       Gezaehlt wird, wie oft Iptr in welchem 64-Byte-Abschnitt lag.
       Nur lesen, nie schreiben: diese Werte braucht der T414 zum Fortsetzen.
       War Doom gar nicht aktiv (wartet auf den Link), sind die Werte noch
       vom letzten Mal - erkannt an identischen Iptr/Wdesc/A/B -> "untaetig".
       Ausgabe beim Beenden in TPROF.TXT (Adresse, Anzahl).
   V9, 2026-11-25: Profiler zeigte 15 % der Rechenzeit in der Vergleichs-
       schleife von DG_DrawFrame8 (Index, wsub und Zaehler je Wort, alles im
       langsamen externen Speicher). Neu: BlockSame vergleicht mit Zeigern,
       8 Woerter je Durchlauf, bricht beim ersten Unterschied ab.
   V10, 2026-11-25: Profiler V9: Blockvergleich immer noch ~9 %, weil
       unveraenderte Bloecke (Rand, Statusleiste) jedes Mal ganz verglichen
       werden. Neu: DG_MarkRows (aus V_MarkRect in V_VIDEO.C und fuer das
       3D-Bild aus I_FinishUpdate) merkt sich geaenderte Zeilen. Nur Bloecke,
       die solche Zeilen beruehren, werden verglichen/gesendet. Sicherheits-
       netz: jedes 35. Bild wird wieder alles verglichen.
       -tprof zaehlt nur noch, waehrend im Level ohne Menue gespielt wird
       (DG_SetProfGate aus I_VIDEO.C); Titelbild/Menue verfaelschen nicht mehr.
   V11, 2026-11-25: Einfrieren im Spiel (nur Strg+Alt+Q half). Vermutung:
       der T414 setzt bei bestimmten Befehlen das Error-Flag (z. B. ldiv-
       Ueberlauf, add-Ueberlauf bei vorzeichenbehafteten Zahlen); im
       HALT-Modus haelt dann der ganze Transputer an. Neu:
       - Doom wird im STOP-Modus gebunden (ilink /s, MKDOOM.BAT): ein Fehler
         haelt nur den Doom-Prozess an, nicht den ganzen Transputer.
       - Waechter (WatchProc, frueher ProfProc) laeuft immer mit hoher
         Prioritaet: fragt das Error-Flag ab (testerr) und merkt sich, wo
         Doom gerade war; merkt sich die letzten 16 Programmstellen.
         Kommen 30 s keine Bilder und Doom rechnet nicht (oder 120 s keine
         Bilder trotz Rechnen = Endlosschleife), schreibt er TFREEZE.TXT
         und beendet Doom sauber (Textmodus zurueck).
       - Fehler ohne Einfrieren werden beim Beenden in TWATCH.TXT notiert.
   V14, 2026-11-26: Bilduebertragung parallel zum Rechnen. Bisher wartete
       Doom in jedem server_transaction, bis DOOMHOST geantwortet hatte (der
       Prozessor stand still, ~19 % "untaetig"). Jetzt kopiert DG_DrawFrame8
       das Bild in sendbuf und uebergibt es per Kanal an einen eigenen
       Sende-Prozess (SendProc); Doom rechnet sofort das naechste Bild.
       Hoechstens ein Bild ist unterwegs (vor dem naechsten wird auf
       ch_done gewartet). Vergleich/Packen laufen ebenfalls im Sende-Prozess.
       Eigene Puffer (smsg/sreply) und ein Semaphor um server_transaction,
       damit Tastenabfragen von Doom nicht mit dem Senden kollidieren.
       -ttimer zeigt Warten/Kopie (Doom steht) und die parallelen Anteile.
   V15, 2026-11-26: -ttimer V14 zeigte 26 ms/Bild "Warten+Bildkopie" -
       fast nur das Kopieren der 64000 Bytes nach sendbuf. Jetzt werden nur
       die Zeilen kopiert, die seit dem letzten Bild als geaendert gemeldet
       sind (rowdirty, wie beim Blockvergleich seit V10). Die uebrigen Zeilen
       stehen unveraendert noch vom letzten Mal in sendbuf. Volle Kopie wie
       bisher, wenn SendFrame ohnehin alles vergleicht: erstes Bild,
       Moduswechsel (-lowres), jedes 35. Bild (Sicherheitsnetz).
       -ttimer zeigt zusaetzlich die kopierten Zeilen je Bild.
   V16, 2026-11-26: Profil V15: memcpy 5,1 %. SendFrame kopierte jeden
       Block (bis 504 Bytes) nach smsg, nur um 4 Bytes Kopf davorzusetzen.
       Jetzt wird der Kopf direkt vor den Block in sendbuf/packbuf geschrieben
       (die 4 Bytes davor werden gesichert und danach zurueckgeschrieben) und
       server_transaction bekommt den Zeiger dorthin. Damit es auch vor
       Block 0 Platz gibt, haben sendbuf und packbuf ein Wort Vorlauf.
       Spart ~17 KB Kopieren je Bild im Sende-Prozess.
   V17, 2026-11-27: -ttimer zeigt, wo die Schleifen aus DRAWINT.C liegen
       (internes RAM endet bei #80000800) und ob sie eingeschaltet sind.
   V18, 2026-11-27: -lowres-Packen ohne Schiebebefehle (Packformat 1).
       Im Low-Detail-Modus sind die Pixel paarweise gleich: Wort 0 = a,a,b,b,
       Wort 1 = c,c,d,d. (w0 & 0x00FF00FF) | (w1 & 0xFF00FF00) ergibt
       a,c,b,d - DOOMHOST (ab Version 4) tauscht beim Verdoppeln zurueck.
       Bisher drei Schiebebefehle je Wort (T414: n+2 Takte), Profil V15
       lowres: 23 % der Rechenzeit im Packen. Ausserdem werden nur noch die
       gemeldeten Zeilen gepackt (wie V15 beim Kopieren), alles nur beim
       Vollvergleich. DGC_MODE sagt das Format im 4. Byte an (alte BTL
       schicken dort 0 = altes Format, neue DOOMHOST verstehen beide).
   V19, 2026-11-27: Profil V18 lowres: PackFrame ~6 % der Rechenzeit. Der
       Compiler holte die beiden Masken je Wort ueber einen Zeiger aus dem
       Code-Bereich (2 Zugriffe ins DRAM), dazu s und d aus dem Workspace -
       10 DRAM-Zugriffe je Ergebniswort. Jetzt __asm mit gajw auf einen
       eigenen 5-Wort-Workspace im internen RAM (di_wpk aus DRAWINT.C):
       W1 = s, W2 = d, W3/W4 = Masken. Bleiben 3 DRAM-Zugriffe (2 lesen,
       1 schreiben). 8 Woerter je __asm-Block, 5 Bloecke je Zeile.
       -nointram: alte C-Schleife. -ttimer zeigt die Lage der Low-Detail-
       Schleifen (DRAWINT.C V19).
   V20, 2026-11-27: nur Versionskennung in TTIMER/TPROF/TWATCH (die
       Aenderung selbst steckt in M_FIXED.C: FixedMul mit lshr).
   V21, 2026-11-28: nur Versionskennung (Aenderung in R_PLANE.C: -nofloor).
   V22, 2026-11-28: nur Versionskennung (Spielstaende: M_CONFIG.C, M_MISC.C,
       G_GAME.C; Taste + fuer groesseres Bild: DOOMHOST Version 5).
   V8a: TPROF.TXT enthaelt zusaetzlich die Adressen von main, DG_DrawFrame8,
       ProfProc und transact als Anker fuer die Zuordnung zu DOOM.MAP.

   Bild, Palette und Tasten gehen ueber iserver-Pakete mit dem eigenen
   Befehl SP_DOOM an DOOMHOST.EXE (Beschreibung in DG_TRANS.H).
   Zeit kommt vom Transputer-Timer (ProcTime), nicht vom PC.

   Bilduebertragung: Bild in Bloecke zu 504 Bytes geteilt (normal 127). Fuer
   jeden Block wird eine Pruefsumme gemerkt; nur Bloecke mit geaenderter Summe
   werden gesendet (Statusleiste, Stillstand -> wenig Verkehr).
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iocntrl.h>
#include <process.h>
#include <channel.h>
#include <semaphor.h>

#include "DOOMGEN.H"
#include "DG_TRANS.H"

#define SCREEN_BYTES  (320 * 200)
#define NBLOCKS       ((SCREEN_BYTES + DG_BLOCKSIZE - 1) / DG_BLOCKSIZE)

static unsigned char msg[512];
static unsigned char reply[512];
/* V7: zuletzt gesendeter Datenstrom (statt Pruefsummen), int = ausgerichtet */
static int prevbuf[SCREEN_BYTES / 4];
static int  force_full = 1;            /* erstes Bild / neue Palette: alles senden */

static int ticks_per_sec;              /* 15625 (niedrige Prioritaet) oder 1000000 */
static int start_ticks;

/* V6: gepacktes Bild fuer -lowres, aktueller Modus (-1 = noch nicht gesendet) */
static int packbuf_mem[1 + SCREEN_BYTES / 4];   /* V16: 1 Wort Vorlauf fuer den Kopf */
#define packbuf (packbuf_mem + 1)
static int cur_halfrows = -1;

/* V6: Zeitmessung -ttimer (alles in Timer-Ticks) */
static int tt_on = 0;
static int tt_started = 0;
static int tt_t0;                      /* Zeitpunkt des ersten Bildes */
static unsigned int tt_link;           /* alle server_transaction-Aufrufe */
static unsigned int tt_linkframe;      /* davon fuer Bilddaten (BLOCK, MODE) */
static unsigned int tt_frame;          /* gesamte Zeit in DG_DrawFrame8 */
static unsigned int tt_sleep;          /* DG_SleepMs */
static unsigned long tt_frames, tt_lowframes, tt_bytes, tt_blocks;
static int done_called = 0;

/* V8: Profiler -tprof. 2 MB in 64-Byte-Abschnitten = 32768 Zaehler */
#define PROF_SHIFT    6
#define PROF_BUCKETS  32768
static unsigned short prof_hist[PROF_BUCKETS];
static volatile int prof_run = 0;
static int prof_on = 0;
static unsigned long prof_samples, prof_idle, prof_outside, prof_full;
static Process *prof_proc;

/* V11: Waechter */
#define WD_LOG 16
static unsigned long err_count = 0;
static int err_n = 0, err_ip[WD_LOG];
static unsigned int err_fr[WD_LOG];
static int ring_ip[WD_LOG], ring_pos = 0;
static void WatchReport(const char *name, const char *why);
static volatile int prof_gate = 0;          /* V10: 1 = im Level, kein Menue */
static unsigned long prof_gated;            /* V10: Stichproben ausserhalb */

/* V10: geaenderte Zeilen des aktuellen Bildes */
static unsigned char rowdirty[200];
static unsigned char rowdirty_tmp[200];    /* V14: Kopie fuer RowsToBlocks */
static unsigned char blockdirty[NBLOCKS];
static volatile unsigned int frame_no = 0;   /* V11: volatile, Waechter liest mit */
#define FULLCHECK_EVERY 35
static void RowsToBlocks(int halfrows, int nblocks);
static void SendSync(void);              /* V14 */
static unsigned long tt_copyrows;        /* V15: kopierte Zeilen (fuer -ttimer) */

/* ein Paket senden, Antwort holen; Laenge wird auf gerade >= 6 aufgefuellt */
/* V14: gemeinsamer Teil, Puffer und Zeitkonto als Parameter. Semaphor,
   weil Doom (Tasten, Palette) und SendProc (Bild) gleichzeitig senden. */
static Semaphore srv_sem = SEMAPHOREINIT(1);

static int transact_buf(unsigned char *m, unsigned char *rp, int len,
                        unsigned int *acc)
{
    int r, t = 0;
    while (len < 6 || (len & 1))
        m[len++] = 0;
    if (tt_on) t = ProcTime();
    SemWait(&srv_sem);
    r = server_transaction((char *) m, len, (char *) rp);
    SemSignal(&srv_sem);
    if (tt_on) *acc += (unsigned int) (ProcTime() - t);
    if (r < 0)
    {
        fprintf(stderr, "DG_TRANS: server_transaction Fehler (Befehl %d)\n", m[1]);
        exit(1);
    }
    return r;
}

/* Doom-Seite (Tasten, Palette, INIT, DONE) */
static int transact(int len)
{
    return transact_buf(msg, reply, len, &tt_link);
}

/* V14: Sende-Prozess (eigene Puffer, eigenes Zeitkonto) */
static unsigned char smsg[512];
static unsigned char sreply[512];
static unsigned int tt_slink;           /* Link-Zeit des Sende-Prozesses */
static unsigned int tt_swork;           /* gesamte Arbeitszeit SendFrame */
static int stransact(int len)
{
    return transact_buf(smsg, sreply, len, &tt_slink);
}

/* V3: Zeitbasis getrennt von DG_Init und bei Bedarf eingerichtet - Doom
   fragt die Zeit schon ab, bevor die Grafik (DG_Init) gestartet wird. */
static void TimerInit(void)
{
    if (ticks_per_sec == 0)
    {
        ticks_per_sec = (ProcGetPriority() == PROC_HIGH) ? 1000000 : 15625;
        start_ticks = ProcTime();
    }
}

/* Ticks -> Millisekunden ohne 32-Bit-Ueberlauf */
static unsigned long TicksToMs(unsigned int t)
{
    unsigned int tps = (unsigned int) ticks_per_sec;
    return (unsigned long) ((t / tps) * 1000u + ((t % tps) * 1000u) / tps);
}

void DG_Init(void)
{
    TimerInit();
    msg[0] = SP_DOOM; msg[1] = DGC_INIT;
    transact(2);
    if (reply[0] != 0)
    {
        fprintf(stderr, "DG_TRANS: DOOMHOST antwortet nicht auf SP_DOOM - "
                        "mit DOOMHOST.EXE statt iserver starten!\n");
        exit(1);
    }
}

/* V6 */
void DG_SetTimerStats(int on)
{
    TimerInit();
    tt_on = on;
}

void DG_SetPalette(unsigned char *rgb)
{
    int half, i;
    SendSync();                             /* V14: altes Bild ganz mit alter Palette */
    for (half = 0; half < 2; half++)        /* 2 x 128 Farben, je 2+2+384 Bytes */
    {
        msg[0] = SP_DOOM; msg[1] = DGC_PALETTE;
        msg[2] = (unsigned char) (half * 128);
        msg[3] = 128;
        for (i = 0; i < 128 * 3; i++)
            msg[4 + i] = (unsigned char) (rgb[half * 384 + i] >> 2);   /* 8 -> 6 Bit */
        transact(4 + 128 * 3);
    }
}

/* V6: Zeilen 0..halfrows-1 auf jedes zweite Pixel verkleinern, Rest
   unveraendert anhaengen. Ergebnis in packbuf, Rueckgabe = Laenge.
   V7: wortweise. Transputer = little endian: Pixel 0 in Bits 0-7 usw.
   Aus zwei Quellwoertern (Pixel 0..7) werden Pixel 0,2,4,6 in einem Wort.
   Voraussetzung: screen ist 4-Byte-ausgerichtet (Z_Malloc liefert das). */
/* V19: ein Ergebniswort: d[j] = (s[a] & W3) | (s[b] & W4).
   ldnl n: A := Wort n ab Adresse A; stnl n: Wort n ab A := B.
   T414 hat 3 Register: s-Wert, Maske -> and -> 2. s-Wert, Maske, 1. Ergebnis */
#define PW(a, b, j) ldl 1; ldnl a; ldl 3; and; ldl 1; ldnl b; ldl 4; and; \
                    or; ldl 2; stnl j;
extern int *di_wpk;                     /* V19: DRAWINT.C */

static int PackFrame(unsigned char *screen, int halfrows,
                     const unsigned char *dirty)
{
    /* V18: Packformat 1 ohne Schieben; dirty != 0: nur gemeldete Zeilen
       (die uebrigen stehen unveraendert vom letzten Mal in packbuf) */
    unsigned int *s, *d;
    int y, x;
    int *wk = di_wpk;                         /* V19 */
    for (y = 0; y < halfrows; y++)
    {
        if (dirty && !dirty[y])
            continue;
        s = (unsigned int *) (screen + y * 320);
        d = (unsigned int *) packbuf + y * 40;
        if (wk)                               /* V19: W im internen RAM */
        {
            wk[1] = (int) s;
            wk[2] = (int) d;
            wk[3] = (int) 0x00FF00FFu;
            wk[4] = (int) 0xFF00FF00u;
            for (x = 0; x < 5; x++)           /* 5 x 8 = 40 Woerter */
            {
                __asm
                {
                    ld wk; gajw; stl 0;
                    PW(0, 1, 0) PW(2, 3, 1) PW(4, 5, 2) PW(6, 7, 3)
                    PW(8, 9, 4) PW(10, 11, 5) PW(12, 13, 6) PW(14, 15, 7)
                    ldl 1; ldc 64; bsub; stl 1; ldl 2; ldc 32; bsub; stl 2;
                    ldl 0; gajw;
                }
            }
            continue;
        }
        for (x = 0; x < 10; x++)              /* 4-fach entrollt, 40 Woerter */
        {
            d[0] = (s[0] & 0x00FF00FFu) | (s[1] & 0xFF00FF00u);
            d[1] = (s[2] & 0x00FF00FFu) | (s[3] & 0xFF00FF00u);
            d[2] = (s[4] & 0x00FF00FFu) | (s[5] & 0xFF00FF00u);
            d[3] = (s[6] & 0x00FF00FFu) | (s[7] & 0xFF00FF00u);
            d += 4;
            s += 8;
        }
    }
    for (y = halfrows; y < 200; y++)
    {
        if (dirty && !dirty[y])
            continue;
        memcpy((unsigned char *) packbuf + halfrows * 160 + (y - halfrows) * 320,
               screen + y * 320, 320);
    }
    return halfrows * 160 + (200 - halfrows) * 320;
}

/* V9: 1 = Block unveraendert. a und b 4-Byte-ausgerichtet. */
static int BlockSame(int *a, int *b, int nw)
{
    while (nw >= 8)
    {
        if (a[0] != b[0] || a[1] != b[1] || a[2] != b[2] || a[3] != b[3] ||
            a[4] != b[4] || a[5] != b[5] || a[6] != b[6] || a[7] != b[7])
            return 0;
        a += 8;
        b += 8;
        nw -= 8;
    }
    while (nw > 0)
    {
        if (*a++ != *b++)
            return 0;
        nw--;
    }
    return 1;
}

/* V14: Bilddaten, die SendProc gerade bearbeitet */
static int sendbuf_mem[1 + SCREEN_BYTES / 4];   /* V16: 1 Wort Vorlauf fuer den Kopf */
#define sendbuf (sendbuf_mem + 1)
static unsigned char srowdirty[200];
static int s_halfrows;
static unsigned int s_frame = 0;
static Channel *ch_start, *ch_done;
static Process *send_proc = NULL;
static int send_busy = 0;               /* Doom-Seite: Bild unterwegs */
static int send_failed = 0;             /* Prozess nicht anlegbar -> seriell */

/* V14: frueherer Inhalt von DG_DrawFrame8 - laeuft im Sende-Prozess */
static void SendFrame(void)
{
    int b, n, nw, off, total, nblocks, checkall, halfrows = s_halfrows;
    unsigned char *p, *src, *screen = (unsigned char *) sendbuf;
    int *ws, *wp;

    if (halfrows < 0 || halfrows > 200) halfrows = 0;
    if (halfrows != cur_halfrows)             /* V6: Modus an DOOMHOST melden */
    {
        smsg[0] = SP_DOOM; smsg[1] = DGC_MODE;
        smsg[2] = (unsigned char) halfrows;
        smsg[3] = 1;                          /* V18: Packformat 1 (a,c,b,d) */
        stransact(4);
        cur_halfrows = halfrows;
        force_full = 1;                       /* Pruefsummen gelten nicht mehr */
    }

    /* V10: nur gemeldete Zeilen pruefen, jedes 35. Bild alles.
       V18: vor das Packen gezogen - PackFrame packt dann auch nur diese. */
    s_frame++;
    checkall = force_full || (s_frame % FULLCHECK_EVERY) == 0;

    if (halfrows > 0)
    {
        total = PackFrame(screen, halfrows, checkall ? 0 : srowdirty);
        src = (unsigned char *) packbuf;
        tt_lowframes++;
    }
    else
    {
        total = SCREEN_BYTES;
        src = screen;
    }
    nblocks = (total + DG_BLOCKSIZE - 1) / DG_BLOCKSIZE;

    if (!checkall)
    {
        memcpy(rowdirty_tmp, srowdirty, sizeof(srowdirty));
        RowsToBlocks(halfrows, nblocks);
    }

    for (b = 0; b < nblocks; b++)
    {
        off = b * DG_BLOCKSIZE;
        n = total - off;
        if (n > DG_BLOCKSIZE) n = DG_BLOCKSIZE;
        if (!checkall && !blockdirty[b])
            continue;                         /* V10: nicht gemeldet */
        p = src + off;

        /* V7: Wortvergleich mit dem zuletzt gesendeten Block */
        nw = n >> 2;
        ws = (int *) p;
        wp = prevbuf + (off >> 2);
        if (!force_full && BlockSame(ws, wp, nw))
            continue;                         /* unveraendert (V9) */
        memcpy(wp, p, (size_t) n);

        if ((n & 1) == 0 && n >= 2)
        {
            /* V16: Kopf direkt vor den Block statt Block nach smsg kopieren.
               p ist wortausgerichtet (Bloecke zu 504 Bytes, Puffer mit Vorlauf).
               transact_buf fuellt nichts auf, weil 4+n gerade und >= 6 ist. */
            unsigned char *h = p - 4;
            int save = *(int *) h;
            h[0] = SP_DOOM; h[1] = DGC_BLOCK;
            h[2] = (unsigned char) (off & 0xFF);
            h[3] = (unsigned char) (off >> 8);
            transact_buf(h, sreply, 4 + n, &tt_slink);
            *(int *) h = save;
        }
        else
        {
            smsg[0] = SP_DOOM; smsg[1] = DGC_BLOCK;
            smsg[2] = (unsigned char) (off & 0xFF);
            smsg[3] = (unsigned char) (off >> 8);
            memcpy(smsg + 4, p, (size_t) n);
            stransact(4 + n);
        }
        tt_bytes += (unsigned long) n;
        tt_blocks++;
    }
    force_full = 0;
}

/* V14: Sende-Prozess, wartet auf ein Bild, sendet es, meldet fertig */
static void SendProc(Process *pp)
{
    int t0;
    (void) pp;
    for (;;)
    {
        (void) ChanInInt(ch_start);
        t0 = ProcTime();
        SendFrame();
        tt_swork += (unsigned int) (ProcTime() - t0);
        ChanOutInt(ch_done, 1);
    }
}

/* V14: auf das Ende der laufenden Uebertragung warten */
static void SendSync(void)
{
    if (send_busy)
    {
        (void) ChanInInt(ch_done);
        send_busy = 0;
    }
}

/* V15: zusammenhaengende geaenderte Zeilen mit je einem memcpy kopieren */
static void CopyDirtyRows(unsigned char *d, unsigned char *s)
{
    int r = 0, r0;
    while (r < 200)
    {
        if (!rowdirty[r])
        {
            r++;
            continue;
        }
        r0 = r;
        while (r < 200 && rowdirty[r])
            r++;
        memcpy(d + r0 * 320, s + r0 * 320, (size_t) ((r - r0) * 320));
        tt_copyrows += (unsigned long) (r - r0);
    }
}

void DG_DrawFrame8(unsigned char *screen, int halfrows)
{
    int t0 = 0, hr;

    if (tt_on)
    {
        t0 = ProcTime();
        if (!tt_started) { tt_started = 1; tt_t0 = t0; }
    }

    if (send_proc == NULL && !send_failed)    /* V14: einmal anlegen */
    {
        ch_start = ChanAlloc();
        ch_done = ChanAlloc();
        if (ch_start != NULL && ch_done != NULL)
            send_proc = ProcAlloc(SendProc, 16384, 0);
        if (send_proc != NULL)
            ProcRun(send_proc);               /* gleiche (niedrige) Prioritaet */
        else
            send_failed = 1;
    }

    SendSync();                               /* vorheriges Bild fertig? */
    /* V15: nur geaenderte Zeilen kopieren, ausser SendFrame vergleicht
       ohnehin alles (dieselbe Bedingung wie checkall in SendFrame).
       cur_halfrows, force_full und s_frame aendert nur SendFrame - nach
       SendSync stehen sie still. */
    hr = (halfrows < 0 || halfrows > 200) ? 0 : halfrows;
    if (force_full || hr != cur_halfrows ||
        ((s_frame + 1) % FULLCHECK_EVERY) == 0)
    {
        memcpy(sendbuf, screen, SCREEN_BYTES);    /* Kopie: Doom darf weiterzeichnen */
        tt_copyrows += 200;
    }
    else
        CopyDirtyRows((unsigned char *) sendbuf, screen);
    memcpy(srowdirty, rowdirty, sizeof(rowdirty));
    memset(rowdirty, 0, sizeof(rowdirty));
    s_halfrows = halfrows;
    frame_no++;                               /* Lebenszeichen fuer den Waechter */

    if (send_failed)
    {
        int t1 = ProcTime();                  /* Notfall: wie bis V13 seriell */
        SendFrame();
        tt_swork += (unsigned int) (ProcTime() - t1);
    }
    else
    {
        ChanOutInt(ch_start, 1);
        send_busy = 1;
    }

    if (tt_on)
    {
        tt_frame += (unsigned int) (ProcTime() - t0);
        tt_frames++;
    }
}

/* doomgeneric erwartet DG_DrawFrame fuer DG_ScreenBuffer - hier ungenutzt,
   I_VIDEO.C ruft direkt DG_DrawFrame8 auf. */
void DG_DrawFrame(void)
{
}

/* Tastenereignisse puffern: ein DGC_KEYS-Paket liefert bis zu ~250 Ereignisse */
static unsigned char keybuf[512];
static int keycount = 0, keypos = 0;

int DG_GetKey(int *pressed, unsigned char *key)
{
    if (keypos >= keycount)
    {
        msg[0] = SP_DOOM; msg[1] = DGC_KEYS;
        transact(2);
        keycount = reply[1];
        memcpy(keybuf, reply + 2, (size_t) (keycount * 2));
        keypos = 0;
        if (keycount == 0)
            return 0;
    }
    *pressed = keybuf[keypos * 2];
    *key = keybuf[keypos * 2 + 1];
    keypos++;
    return 1;
}

uint32_t DG_GetTicksMs(void)
{
    unsigned int d;
    TimerInit();
    d = (unsigned int) (ProcTime() - start_ticks);
    return (uint32_t) TicksToMs(d);
}

void DG_SleepMs(uint32_t ms)
{
    /* ProcWait wartet in Timer-Ticks */
    unsigned int t;
    int t0 = 0;
    TimerInit();
    t = (unsigned int) ticks_per_sec / 1000u * ms;
    if (ticks_per_sec == 15625)
        t = (ms * 15625u) / 1000u;
    if (t > 0)
    {
        if (tt_on) t0 = ProcTime();
        ProcWait((int) t);
        if (tt_on) tt_sleep += (unsigned int) (ProcTime() - t0);
    }
}

void DG_SetWindowTitle(const char *title)
{
    (void) title;
}

int main(int argc, char **argv);    /* V8a: fuer die Anker-Adresse */

/* V8: Profiler-Prozess (hohe Prioritaet, Timer in Mikrosekunden).
   V11: zugleich Waechter, laeuft immer (ohne -tprof alle 4 ms). */
static void ProfProc(Process *p)
{
    volatile int *save = (volatile int *) 0x80000000;   /* Wortadressen */
    int w, ip, a, b, ok, active, now;
    int lw = 0, lip = 0, la = 0, lb = 0;
    unsigned int idx, n = 0, lastframe = 0;
    int t_frame, t_active;
    (void) p;
    t_frame = t_active = ProcTime();
    while (prof_run)
    {
        if (prof_on)
            ProcWait(900 + (int) ((n * 37u) % 200u));   /* 0,9..1,1 ms */
        else
            ProcWait(4000);
        n++;
        w  = save[11];          /* 0x8000002C WdescIntSaveLoc */
        ip = save[12];          /* 0x80000030 IptrIntSaveLoc  */
        a  = save[13];          /* 0x80000034 AregIntSaveLoc  */
        b  = save[14];          /* 0x80000038 BregIntSaveLoc  */
        active = !(ip == lip && w == lw && a == la && b == lb);
        lip = ip; lw = w; la = a; lb = b;
        now = ProcTime();

        /* V11: Error-Flag abfragen (testerr: A = 0 wenn gesetzt, loescht es) */
        ok = 1;
        __asm
        {
            testerr;
            st ok;
        }
        if (!ok)
        {
            err_count++;
            if (err_n < WD_LOG)
            {
                err_ip[err_n] = ip;
                err_fr[err_n] = frame_no;
                err_n++;
            }
        }

        /* V11: Einfrieren erkennen */
        if (active)
        {
            t_active = now;
            ring_ip[ring_pos] = ip;
            ring_pos = (ring_pos + 1) % WD_LOG;
        }
        if (frame_no != lastframe)
        {
            lastframe = frame_no;
            t_frame = now;
        }
        if (lastframe > 0)
        {
            if (ProcTimeMinus(now, t_frame) > 30000000 &&
                ProcTimeMinus(now, t_active) > 30000000)
            {
                WatchReport("TFREEZE.TXT", "30 s kein Bild, Doom rechnet nicht (angehalten)");
                exit(3);
            }
            if (ProcTimeMinus(now, t_frame) > 120000000)
            {
                WatchReport("TFREEZE.TXT", "120 s kein Bild, Doom rechnet (Endlosschleife?)");
                exit(3);
            }
        }

        if (!prof_on)
            continue;
        prof_samples++;
        if (!prof_gate)
        {
            prof_gated++;       /* V10: Titel, Menue, Zwischenbilder */
            continue;
        }
        if (!active)
        {
            prof_idle++;        /* Doom wurde nicht unterbrochen */
            continue;
        }
        idx = ((unsigned int) ip - 0x80000000u) >> PROF_SHIFT;
        if (idx >= PROF_BUCKETS)
            prof_outside++;
        else if (prof_hist[idx] < 65535u)
            prof_hist[idx]++;
        else
            prof_full++;
    }
}

/* V11: Bericht des Waechters (Datei + Bildschirm) */
static void WatchReport(const char *name, const char *why)
{
    FILE *f;
    int i, k;
    f = fopen(name, "w");
    printf("\nDOOM-Waechter: %s -> %s\n", why, name);
    if (f == NULL)
        return;
    fprintf(f, "TWATCH DOOM V22: %s\n", why);
    fprintf(f, "Bild-Nr %u, Error-Flag %lu mal gesetzt\n", frame_no, err_count);
    fprintf(f, "Anker main %08X DG_DrawFrame8 %08X ProfProc %08X transact %08X\n",
            (unsigned int) main, (unsigned int) DG_DrawFrame8,
            (unsigned int) ProfProc, (unsigned int) transact);
    fprintf(f, "Fehlerstellen (Iptr, Bild-Nr):\n");
    for (i = 0; i < err_n; i++)
        fprintf(f, "  F %08X %u\n", err_ip[i], err_fr[i]);
    fprintf(f, "Letzte Programmstellen (alt -> neu):\n");
    for (i = 0; i < WD_LOG; i++)
    {
        k = (ring_pos + i) % WD_LOG;
        if (ring_ip[k] != 0)
            fprintf(f, "  L %08X\n", ring_ip[k]);
    }
    fprintf(f, "Gesicherte Register: Wdesc %08X Iptr %08X A %08X B %08X C %08X\n",
            ((volatile int *) 0x80000000)[11], ((volatile int *) 0x80000000)[12],
            ((volatile int *) 0x80000000)[13], ((volatile int *) 0x80000000)[14],
            ((volatile int *) 0x80000000)[15]);
    fclose(f);
}

/* V11: Waechter immer starten (aus I_InitGraphics) */
void DG_WatchStart(int profile)
{
    TimerInit();
    if (prof_run)
        return;
    if (ProcGetPriority() == PROC_HIGH)
    {
        printf("Waechter: Doom laeuft mit hoher Prioritaet - nicht moeglich\n");
        return;
    }
    prof_on = profile;
    prof_run = 1;
    prof_proc = ProcAlloc(ProfProc, 4096, 0);
    if (prof_proc == NULL)
    {
        printf("Waechter: ProcAlloc fehlgeschlagen\n");
        prof_run = 0;
        prof_on = 0;
        return;
    }
    ProcRunHigh(prof_proc);
}

/* V10 */
void DG_SetProfGate(int on)
{
    prof_gate = on;
}

/* V10: Zeilen y..y+h-1 als geaendert merken (aus V_MarkRect, I_FinishUpdate) */
void DG_MarkRows(int y, int h)
{
    int e = y + h;
    if (y < 0) y = 0;
    if (e > 200) e = 200;
    if (e > y)
        memset(rowdirty + y, 1, (size_t) (e - y));
}

/* V10: geaenderte Zeilen -> Bloecke im (evtl. gepackten) Datenstrom */
static void RowsToBlocks(int halfrows, int nblocks)
{
    int r, s, len, b0, b1;
    memset(blockdirty, 0, (size_t) nblocks);
    for (r = 0; r < 200; r++)
    {
        if (!rowdirty_tmp[r])
            continue;
        if (r < halfrows) { s = r * 160; len = 160; }
        else              { s = halfrows * 160 + (r - halfrows) * 320; len = 320; }
        b0 = s / DG_BLOCKSIZE;
        b1 = (s + len - 1) / DG_BLOCKSIZE;
        if (b1 >= nblocks) b1 = nblocks - 1;
        while (b0 <= b1)
            blockdirty[b0++] = 1;
    }
}

/* V8, V11: -tprof = Waechter mit Profil */
void DG_ProfStart(void)
{
    DG_WatchStart(1);
}

static void ProfReport(void)
{
    FILE *f;
    unsigned int i;
    prof_run = 0;
    f = fopen("TPROF.TXT", "w");
    if (f == NULL)
    {
        printf("-tprof: TPROF.TXT nicht schreibbar\n");
        return;
    }
    fprintf(f, "TPROF DOOM V22 - Abschnitt %d Bytes\n", 1 << PROF_SHIFT);
    fprintf(f, "Stichproben %lu untaetig %lu ausserhalb %lu voll %lu nichtimlevel %lu\n",
            prof_samples, prof_idle, prof_outside, prof_full, prof_gated);
    /* V8a: Anker - echte Adressen bekannter Funktionen, damit die relativen
       Adressen aus DOOM.MAP/ilist auf die Stichproben umgerechnet werden koennen */
    fprintf(f, "Anker main %08X DG_DrawFrame8 %08X ProfProc %08X transact %08X\n",
            (unsigned int) main, (unsigned int) DG_DrawFrame8,
            (unsigned int) ProfProc, (unsigned int) transact);
    for (i = 0; i < PROF_BUCKETS; i++)
        if (prof_hist[i] != 0)
            fprintf(f, "%08X %u\n", 0x80000000u + (i << PROF_SHIFT),
                    (unsigned int) prof_hist[i]);
    fclose(f);
    printf("-tprof: %lu Stichproben (%lu untaetig) in TPROF.TXT\n",
           prof_samples, prof_idle);
}

/* V6: eine Zeile auf Bildschirm und in TTIMER.TXT */
static void TTLine(FILE *f, const char *s)
{
    fputs(s, stdout);
    if (f != NULL) fputs(s, f);
}

/* V6: Ergebnis von -ttimer ausgeben (nach DGC_DONE, also im Textmodus) */
static void TTReport(void)
{
    char line[160];
    FILE *f;
    unsigned int total;
    unsigned long ms_total, ms_link, ms_linkf, ms_other, ms_frame, ms_pack,
                  ms_sleep, ms_calc, fr;

    if (!tt_started || tt_frames == 0)
    {
        printf("-ttimer: keine Bilder gemessen\n");
        return;
    }
    total = (unsigned int) (ProcTime() - tt_t0);
    ms_total = TicksToMs(total);
    /* V14: Doom-Seite: tt_link = sonstiger Link (Tasten, Palette),
       tt_frame = Warten auf SendProc + Kopie. Parallel: tt_slink, tt_swork. */
    ms_link  = TicksToMs(tt_link);
    ms_other = ms_link;
    ms_frame = TicksToMs(tt_frame);
    ms_linkf = TicksToMs(tt_slink);
    ms_pack  = TicksToMs(tt_swork) - ms_linkf;    /* Packen + Vergleich */
    if ((long) ms_pack < 0) ms_pack = 0;
    ms_sleep = TicksToMs(tt_sleep);
    ms_calc  = ms_total - ms_frame - ms_other - ms_sleep;
    if ((long) ms_calc < 0) ms_calc = 0;
    fr = tt_frames;
    if (ms_total == 0) ms_total = 1;

    f = fopen("TTIMER.TXT", "w");
#define PERFRAME(x)  (unsigned long) ((x) / fr), (unsigned long) (((x) * 10ul / fr) % 10ul)
#define PERCENT(x)   (unsigned long) ((x) * 100ul / ms_total)
    TTLine(f, "\n-ttimer: Zeitmessung auf dem Transputer (DOOM V22)\n");
    sprintf(line, "  Bilder gesendet:        %lu (davon %lu mit -lowres-Packung)\n",
            fr, tt_lowframes);
    TTLine(f, line);
    sprintf(line, "  Messdauer:              %lu ms\n", ms_total);
    TTLine(f, line);
    sprintf(line, "  Bilder pro Sekunde:     %lu.%lu\n",
            fr * 1000ul / ms_total, (fr * 10000ul / ms_total) % 10ul);
    TTLine(f, line);
    TTLine(f, "  Zeit pro Bild (Mittel):\n");
    sprintf(line, "    Rechnen T414:         %lu.%lu ms  (%lu %%)  Spiellogik + Rendern\n",
            PERFRAME(ms_calc), PERCENT(ms_calc));
    TTLine(f, line);
    sprintf(line, "    Warten+Bildkopie:     %lu.%lu ms  (%lu %%)  Doom steht\n",
            PERFRAME(ms_frame), PERCENT(ms_frame));
    TTLine(f, line);
    TTLine(f, "  Parallel im Sende-Prozess (ueberlappt mit Rechnen):\n");
    sprintf(line, "    Link Bilddaten:       %lu.%lu ms\n", PERFRAME(ms_linkf));
    TTLine(f, line);
    sprintf(line, "    Packen+Vergleich:     %lu.%lu ms\n", PERFRAME(ms_pack));
    TTLine(f, line);
    sprintf(line, "    Link sonstiges:       %lu.%lu ms  (%lu %%)  Tasten, Palette\n",
            PERFRAME(ms_other), PERCENT(ms_other));
    TTLine(f, line);
    sprintf(line, "    Warten (Sleep):       %lu.%lu ms  (%lu %%)\n",
            PERFRAME(ms_sleep), PERCENT(ms_sleep));
    TTLine(f, line);
    sprintf(line, "  Bilddaten:              %lu Bytes/Bild, %lu Bloecke/Bild\n",
            tt_bytes / fr, tt_blocks / fr);
    TTLine(f, line);
    sprintf(line, "  Bildkopie:              %lu von 200 Zeilen/Bild (V15)\n",
            tt_copyrows / fr);
    TTLine(f, line);
    {
        /* V17: Lage der Zeichenschleifen (DRAWINT.C) */
        extern int *di_wp;
        extern void DI_Addr(unsigned int *a);
        unsigned int a[8];                    /* V19: 8 Eintraege */
        DI_Addr(a);
        sprintf(line, "  Internes RAM (V17):     %s, W %08X Spalte %08X Zeile %08X Ende %08X\n",
                di_wp ? "ein" : "aus (-nointram)", a[0], a[1], a[2], a[3]);
        TTLine(f, line);
        sprintf(line, "                          %s\n",
                a[3] <= 0x80000800u ? "alles im internen RAM (bis #80000800)" :
                a[2] < 0x80000800u ? "Spalte intern, Zeile teilweise extern" :
                a[1] < 0x80000800u ? "Spalte intern, Zeile extern" :
                "NICHT im internen RAM - Link-Reihenfolge pruefen!");
        TTLine(f, line);
        /* V19: Low-Detail-Schleifen */
        sprintf(line, "  Low-Detail (V19):       %s, Code %u von %u Bytes, Ende %08X\n",
                a[4] == 1 ? "intern kopiert" :
                a[4] == 2 ? "extern (Platz zu klein)" :
                a[4] == 3 ? "C (-nointram)" : "nicht benutzt",
                a[6], a[7], a[5]);
        TTLine(f, line);
    }
    if (ms_linkf > 0)
    {
        sprintf(line, "  Link-Durchsatz Bilder:  %lu KByte/s (1 KByte = 1000 Bytes)\n",
                tt_bytes / ms_linkf);
        TTLine(f, line);
    }
    if (f != NULL)
    {
        fclose(f);
        TTLine(NULL, "  (auch in TTIMER.TXT gespeichert)\n");
    }
#undef PERFRAME
#undef PERCENT
}

/* Beim Beenden: Textmodus wiederherstellen (aus I_ShutdownGraphics) */
void DG_Done(void)
{
    if (done_called) return;
    done_called = 1;
    SendSync();                         /* V14: laufendes Bild abwarten */
    msg[0] = SP_DOOM; msg[1] = DGC_DONE;
    transact(2);
    if (tt_on)
        TTReport();
    if (prof_on)
        ProfReport();
    prof_run = 0;
    if (err_count > 0)                  /* V11 */
        WatchReport("TWATCH.TXT", "Error-Flag waehrend des Spiels gesetzt");
}

/* Hauptprogramm (doomgeneric ueberlaesst main() der Plattform) */
int main(int argc, char **argv)
{
    doomgeneric_Create(argc, argv);
    for (;;)
        doomgeneric_Tick();
    return 0;
}
