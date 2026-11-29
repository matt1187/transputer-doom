/* DRAWINT.C - Spalten- und Zeilenschleife von R_DrawColumn/R_DrawSpan im
   internen RAM des T414.  V17, 2026-11-26/27.  V19, 2026-11-27 (unten).

   Warum: Messprogramm WSTEST V16b (Spaltenschleife, 1,28 Mio. Pixel):
       C, Code extern, Workspace extern (Doom bis V16)    8592 ns/Pixel
       C, Code intern, Workspace extern                    7181 ns/Pixel
       __asm+gajw, Code extern, W intern                   6437 ns/Pixel
       __asm+gajw, Code intern, W intern                   4860 ns/Pixel
   Die Hema-Karte hat 5-Zyklen-DRAM bei 15 MHz (333 ns je Zugriff), das
   interne RAM (2 KB ab #80000000) braucht einen Takt. Doom arbeitet mit
   dem Stapel im externen RAM (Wdesc #801FFD01), und der T414 hat nur drei
   Register - jede lokale Variable der Schleife geht ins DRAM.

   Wie:
   - Dieses Modul steht in DOOM.LNK direkt nach CENTRY.LIB/LIBC.LIB. Damit
     liegt sein Code im internen RAM (CENTRY belegt etwa #8000025C..
     #8000064C, frei sind ~430 Bytes bis #80000800). Die Reihenfolge darin:
     W-Bereich, DI_Column, DI_Span, DI_End - die Spaltenschleife zuerst,
     weil sie am meisten bringt. Was nicht mehr passt, liegt extern und
     laeuft trotzdem (nur langsamer). -ttimer zeigt die Adressen.
   - W: 8 Woerter Workspace, ein String im Code-Bereich (der Compiler legt
     Strings in den Code), also ebenfalls im internen RAM.
   - Die Schleife steht in __asm. "ld w; gajw" setzt den Workspace-Zeiger
     auf W (A = alter Zeiger, stl 0 sichert ihn), "ldl 0; gajw" schaltet
     zurueck. Dazwischen keine Sprungbefehle - der Prozess kann dort nicht
     umgeschaltet werden. Ein Prozess hoher Prioritaet (Profiler, Waechter)
     darf unterbrechen, er hat seinen eigenen Workspace.
   - Spalte: wortgleich mit ColAsmI aus WSINT.C (WSTEST V16b, Bild OK).
   - Zeile (Span): dieselbe Rechnung wie R_DrawSpan V13:
       Index = (pb[3] >> 2) | ((pb[1] & 0xfc) << 4), position += step
     (pb = Bytes von position).
   - -nointram schaltet zurueck auf die C-Schleifen (DI_Setup(0)).

   V19, 2026-11-27: Low-Detail (-lowres, F5) und Packen.
   - Profil V18 lowres: R_DrawColumnLow 10,9 % + R_DrawSpanLow 7,7 %, beide
     noch C im externen RAM. Die Highres-Schleifen DI_Column/DI_Span werden
     im Low-Detail-Modus nicht benutzt - ihr Platz im internen RAM ist frei.
   - Neu: DI_ColumnLow / DI_SpanLow (gleiche Technik, jedes Pixel doppelt:
     dest und dest+1). Sie stehen HINTER DI_End, also im externen RAM.
     DI_Mode(1) (aus R_ExecuteSetViewSize) sichert einmal den Bereich
     DI_Column..DI_End (malloc) und kopiert DI_ColumnLow und DI_SpanLow
     dorthin. DI_Mode(0) schreibt die Sicherung zurueck. Das geht, weil der
     Code der Schleifen nicht an seine Adresse gebunden ist: Spruenge sind
     relativ, keine Aufrufe, keine Strings; di_wp kommt ueber den
     Static-Zeiger. Geprueft an der Disassemblierung von DI_Column (V18).
   - Passt das Paar nicht in den Bereich (Laengen werden zur Laufzeit aus
     den Funktionsadressen bestimmt) oder scheitert malloc, laufen
     DI_ColumnLow/DI_SpanLow an ihrem Platz im externen RAM (W intern -
     trotzdem schneller als C). -ttimer zeigt, was passiert ist.
   - Spalte 3-fach, Zeile 2-fach entrollt, damit beide in den Platz passen.
   - W hat jetzt 9 Woerter (W8 = Zwischenwert in DI_SpanLow), dazu ein
     eigener 5-Wort-Bereich fuer PackFrame in DG_TRANS.C (di_wpk). Eigener
     Bereich, weil PackFrame im Sende-Prozess laeuft: zwischen zwei
     __asm-Bloecken von DI_Column (C-Schleife mit Sprung) darf der T414
     auf den Sende-Prozess umschalten - der darf W dann nicht anfassen.
   - Folge fuer Highres: der Code beginnt 24 Bytes spaeter, von DI_Span
     liegen etwa 24 Bytes mehr im externen RAM (Ende der Schleife).
*/

#include <stdlib.h>   /* V19: malloc */
#include <string.h>   /* V19: memcpy */

int *di_wp = 0;     /* W (wortausgerichtet), 0 = C-Schleifen benutzen */
int *di_wpk = 0;    /* V19: W fuer PackFrame (DG_TRANS.C), 0 = C */

/* V19: Low-Detail-Schleifen, 0 = C-Schleifen in R_DRAW.C */
void (*di_collow)(unsigned char *, unsigned char *, unsigned char *,
                  int, int, int) = 0;
void (*di_spanlow)(unsigned char *, unsigned char *, unsigned char *,
                   unsigned int, unsigned int, int) = 0;

/* Spalte: W1 dest, W2 frac, W3 fracstep, W4 source, W5 cmap,
   W6 = Adresse von Byte 2 von frac (= frac >> 16).
   sb speichert B an Adresse A; bsub = A+B ohne Ueberlaufpruefung;
   sum = A+B ohne Ueberlaufpruefung. */
#define CPIX ldl 6; lb; ldc 127; and; ldl 4; bsub; lb; ldl 5; bsub; lb; \
             ldl 1; sb; ldl 1; ldc 320; bsub; stl 1; ldl 2; ldl 3; sum; stl 2;

/* Zeile: W1 dest, W2 position, W3 step, W4 source, W5 cmap,
   W6 = Adresse Byte 3 von position, W7 = Adresse Byte 1.
   shr/shl: A := B >> A bzw. B << A. */
#define SPIX ldl 6; lb; ldc 2; shr; ldl 7; lb; ldc 252; and; ldc 4; shl; \
             or; ldl 4; bsub; lb; ldl 5; bsub; lb; \
             ldl 1; sb; ldl 1; ldc 1; bsub; stl 1; ldl 2; ldl 3; sum; stl 2;

/* Platz fuer W: 8 Woerter + 3 Bytes zum Ausrichten.
   V19: 9 Woerter (DI_*) + 5 Woerter (PackFrame) + 3 Bytes = 59 Zeichen */
static char *DI_W(void)
{
    return "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW";
}

void DI_Column(unsigned char *dest, unsigned char *source, unsigned char *cmap,
               int frac, int fracstep, int count)
{
    int *w = di_wp;
    w[1] = (int) dest;
    w[2] = frac;
    w[3] = fracstep;
    w[4] = (int) source;
    w[5] = (int) cmap;
    w[6] = (int) (((unsigned char *) &w[2]) + 2);
    count++;                        /* do..while(count--) = count+1 Pixel */
    while (count >= 4)
    {
        __asm
        {
            ld w; gajw; stl 0;
            CPIX CPIX CPIX CPIX
            ldl 0; gajw;
        }
        count -= 4;
    }
    while (count > 0)
    {
        __asm
        {
            ld w; gajw; stl 0;
            CPIX
            ldl 0; gajw;
        }
        count--;
    }
}

void DI_Span(unsigned char *dest, unsigned char *source, unsigned char *cmap,
             unsigned int position, unsigned int step, int count)
{
    int *w = di_wp;
    w[1] = (int) dest;
    w[2] = (int) position;
    w[3] = (int) step;
    w[4] = (int) source;
    w[5] = (int) cmap;
    w[6] = (int) (((unsigned char *) &w[2]) + 3);
    w[7] = (int) (((unsigned char *) &w[2]) + 1);
    count++;
    while (count >= 4)
    {
        __asm
        {
            ld w; gajw; stl 0;
            SPIX SPIX SPIX SPIX
            ldl 0; gajw;
        }
        count -= 4;
    }
    while (count > 0)
    {
        __asm
        {
            ld w; gajw; stl 0;
            SPIX
            ldl 0; gajw;
        }
        count--;
    }
}

/* Markiert das Ende dieses Moduls im Speicher (fuer die Anzeige) */
void DI_End(void)
{
}

/* ---------------------------------------------------------------- V19
   Ab hier externes RAM. DI_ColumnLow/DI_SpanLow werden fuer den
   Low-Detail-Modus an die Stelle von DI_Column kopiert (DI_Mode).
   Nichts darin darf von seiner Adresse abhaengen: keine Aufrufe, keine
   Strings, keine Tabellen - nur relative Spruenge. */

/* Spalte doppelt: wie CPIX, Pixel nach W7, dann an dest und dest+1 */
#define CPIXL ldl 6; lb; ldc 127; and; ldl 4; bsub; lb; ldl 5; bsub; lb; \
              stl 7; ldl 7; ldl 1; sb; ldl 7; ldl 1; ldc 1; bsub; sb; \
              ldl 1; ldc 320; bsub; stl 1; ldl 2; ldl 3; sum; stl 2;

/* Zeile doppelt: wie SPIX, Pixel nach W8, dest[0], dest[1], dest += 2 */
#define SPIXL ldl 6; lb; ldc 2; shr; ldl 7; lb; ldc 252; and; ldc 4; shl; \
              or; ldl 4; bsub; lb; ldl 5; bsub; lb; \
              stl 8; ldl 8; ldl 1; sb; ldl 8; ldl 1; ldc 1; bsub; sb; \
              ldl 1; ldc 2; bsub; stl 1; ldl 2; ldl 3; sum; stl 2;

/* R_DrawColumnLow: dest = linke Spalte, dest2 = dest + 1 (columnofs[x+1]) */
void DI_ColumnLow(unsigned char *dest, unsigned char *source,
                  unsigned char *cmap, int frac, int fracstep, int count)
{
    int *w = di_wp;
    w[1] = (int) dest;
    w[2] = frac;
    w[3] = fracstep;
    w[4] = (int) source;
    w[5] = (int) cmap;
    w[6] = (int) (((unsigned char *) &w[2]) + 2);
    count++;                        /* do..while(count--) = count+1 Pixel */
    while (count >= 3)
    {
        __asm
        {
            ld w; gajw; stl 0;
            CPIXL CPIXL CPIXL
            ldl 0; gajw;
        }
        count -= 3;
    }
    while (count > 0)
    {
        __asm
        {
            ld w; gajw; stl 0;
            CPIXL
            ldl 0; gajw;
        }
        count--;
    }
}

/* R_DrawSpanLow: dest schon fuer ds_x1 << 1 berechnet, 2 Bytes je Pixel */
void DI_SpanLow(unsigned char *dest, unsigned char *source, unsigned char *cmap,
                unsigned int position, unsigned int step, int count)
{
    int *w = di_wp;
    w[1] = (int) dest;
    w[2] = (int) position;
    w[3] = (int) step;
    w[4] = (int) source;
    w[5] = (int) cmap;
    w[6] = (int) (((unsigned char *) &w[2]) + 3);
    w[7] = (int) (((unsigned char *) &w[2]) + 1);
    count++;
    while (count >= 2)
    {
        __asm
        {
            ld w; gajw; stl 0;
            SPIXL SPIXL
            ldl 0; gajw;
        }
        count -= 2;
    }
    while (count > 0)
    {
        __asm
        {
            ld w; gajw; stl 0;
            SPIXL
            ldl 0; gajw;
        }
        count--;
    }
}

/* Markiert das Ende der Low-Schleifen */
void DI_LowEnd(void)
{
}

/* V19: Zustand fuer DI_Mode und -ttimer */
static int di_want = 0;             /* gewuenschter Modus (detailshift) */
static int di_cur = 0;              /* 1 = Low-Code steht im internen RAM */
static unsigned char *di_save = 0;  /* Sicherung DI_Column..DI_End */
static int di_lowstat = 0;          /* 0 unbenutzt, 1 intern, 2 extern, 3 C */

static void DI_Apply(void)
{
    unsigned char *hc = (unsigned char *) DI_Column;
    unsigned char *he = (unsigned char *) DI_End;
    unsigned char *lc = (unsigned char *) DI_ColumnLow;
    unsigned char *ls = (unsigned char *) DI_SpanLow;
    unsigned char *le = (unsigned char *) DI_LowEnd;
    int hsz = (int) (he - hc), csz = (int) (ls - lc), ssz = (int) (le - ls);

    if (!di_want)
    {
        if (di_cur)                 /* Highres-Code zurueckschreiben */
            memcpy(hc, di_save, (size_t) hsz);
        di_cur = 0;
        di_collow = 0;
        di_spanlow = 0;
        return;
    }
    if (!di_wp)                     /* -nointram */
    {
        di_collow = 0;
        di_spanlow = 0;
        di_lowstat = 3;
        return;
    }
    if (di_cur)
        return;
    /* Reihenfolge im Speicher pruefen, dann Platz */
    if (hsz > 0 && csz > 0 && ssz > 0 && csz + ssz <= hsz)
    {
        if (di_save == 0)
            di_save = (unsigned char *) malloc((size_t) hsz);
        if (di_save != 0)
        {
            memcpy(di_save, hc, (size_t) hsz);
            memcpy(hc, lc, (size_t) csz);
            memcpy(hc + csz, ls, (size_t) ssz);
            di_collow = (void (*)(unsigned char *, unsigned char *,
                                  unsigned char *, int, int, int)) hc;
            di_spanlow = (void (*)(unsigned char *, unsigned char *,
                                   unsigned char *, unsigned int,
                                   unsigned int, int)) (hc + csz);
            di_cur = 1;
            di_lowstat = 1;
            return;
        }
    }
    di_collow = DI_ColumnLow;       /* passt nicht: extern laufen lassen */
    di_spanlow = DI_SpanLow;
    di_lowstat = 2;
}

/* V19: aus R_ExecuteSetViewSize, low = detailshift */
void DI_Mode(int low)
{
    di_want = low ? 1 : 0;
    DI_Apply();
}

/* on = 0: C-Schleifen (-nointram), sonst W einrichten */
void DI_Setup(int on)
{
    char *r = DI_W();
    di_wp = on ? (int *) (((unsigned int) r + 3u) & ~3u) : 0;
    di_wpk = on ? di_wp + 9 : 0;    /* V19 */
    DI_Apply();                     /* V19: DI_Mode kam evtl. schon vorher */
}

/* Adressen fuer -ttimer: W, Spalte, Zeile, Ende.
   V19: a[4] = Low-Detail (0 unbenutzt, 1 intern, 2 extern, 3 C),
   a[5] = Ende des Low-Codes im internen Bereich, a[6]/a[7] = Laenge
   Low-Code / Platz. a muss 8 Eintraege haben. */
void DI_Addr(unsigned int *a)
{
    unsigned char *hc = (unsigned char *) DI_Column;
    unsigned char *lc = (unsigned char *) DI_ColumnLow;
    unsigned char *le = (unsigned char *) DI_LowEnd;
    a[0] = (unsigned int) DI_W();
    a[1] = (unsigned int) DI_Column;
    a[2] = (unsigned int) DI_Span;
    a[3] = (unsigned int) DI_End;
    a[4] = (unsigned int) di_lowstat;
    a[5] = (unsigned int) (hc + (le - lc));
    a[6] = (unsigned int) (le - lc);
    a[7] = (unsigned int) ((unsigned char *) DI_End - hc);
}
