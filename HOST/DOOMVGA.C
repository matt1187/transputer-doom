/*
 *  DOOMVGA.C - Zusatzbefehl SP_DOOM (200) fuer DOOMHOST (Open Watcom, 16 Bit).
 *  Version 1, 2026-11-23. V6 (2026-11-24): Befehl 6 MODE fuer -lowres.
 *  Version 4 (DOOM V18, 2026-11-27): MODE hat ein 4. Byte = Packformat.
    (Version 5, DOOM V22, 2026-11-28: Tasten + fuer groesseres Bild, s. Translate)
 *    0 (alte DOOM.BTL): jedes Byte = ein Pixelpaar, der Reihe nach.
 *    1 (ab V18): je 4 Bytes a,c,b,d -> Pixelpaare a,b,c,d. Der Transputer
 *      packt so ohne Schiebebefehle: (w0 & 0x00FF00FF) | (w1 & 0xFF00FF00).
 *    Alte DOOM.BTL schicken im 4. Byte immer 0 (Paket mit Nullen auf 6 Bytes
 *    aufgefuellt), laufen also weiter.
 *
 *  Gegenstueck zu DG_TRANS.C auf dem Transputer (Paketformat in DG_TRANS.H):
 *    1 INIT     VGA-Modus 13h, eigene Tastatur-Interruptroutine
 *    2 PALETTE  [erster][Anzahl][R,G,B je 0..63]
 *    3 BLOCK    [Offset lo][Offset hi][Bildbytes]  -> direkt in A000:Offset
 *    4 KEYS     Antwort [0][n][gedrueckt,Doom-Taste]*n
 *    5 DONE     Textmodus, Tastatur zurueck
 *    6 MODE     [halbe Zeilen n][Packformat, ab V18]  V6: Zeilen 0..n-1 kommen nur mit jedem
 *               zweiten Pixel (160 Bytes) und werden hier verdoppelt; der
 *               BLOCK-Offset zaehlt dann im gepackten Datenstrom. n=0: normal.
 *
 *  Tastatur: eigene INT-9-Routine, weil Doom Druecken UND Loslassen braucht
 *  (das BIOS meldet kein Loslassen). Notausstieg: Strg+Alt+Q.
 *  Tastaturbelegung deutsch (QWERTZ): Y und Z wie beschriftet.
 *  Version 5: Doom vergroessert Bild und Karte mit "=" (US-Taste rechts neben
 *  der 0). Auf der deutschen Tastatur liegt dort Akzent, "+" kam als "]" an
 *  und wirkte nicht. Jetzt geben "+" und Ziffernblock-"+" ein "=", die
 *  Taste "-" (neben dem Punkt) ein "-".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <dos.h>
#include <i86.h>
#include "inmos.h"
#include "iserver.h"
#include "pack.h"

#define SP_DOOM      200
#define DGC_INIT     1
#define DGC_PALETTE  2
#define DGC_BLOCK    3
#define DGC_KEYS     4
#define DGC_DONE     5
#define DGC_MODE     6          /* V6 */

#define LAYOUT_DE    1          /* 1: Y/Z vertauscht wie auf deutscher Tastatur */

extern BYTE Tbuf[];

volatile int DoomAbort = 0;     /* von WLINK.C abgefragt */

/* ---------------------------------------------------------------- Tastatur */
static void (__interrupt __far *OldInt9)(void) = 0;
static volatile unsigned char ScanBuf[256];
static volatile unsigned char ScanHead = 0, ScanTail = 0;
static volatile unsigned char CtrlDown = 0, AltDown = 0;
static int Active = 0;

static void __interrupt __far KbdIsr(void)
{
    unsigned char sc = (unsigned char) inp(0x60);
    unsigned char next = (unsigned char) (ScanHead + 1);

    if ((sc & 0x7F) == 0x1D) CtrlDown = !(sc & 0x80);
    if ((sc & 0x7F) == 0x38) AltDown = !(sc & 0x80);
    if (sc == 0x10 && CtrlDown && AltDown)     /* Strg+Alt+Q */
        DoomAbort = 1;

    if (next != ScanTail)                      /* Puffer voll -> verwerfen */
    {
        ScanBuf[ScanHead] = sc;
        ScanHead = next;
    }
    outp(0x20, 0x20);                          /* EOI an den Interrupt-Controller */
}

/* Doom-Tastencodes (DOOMKEYS.H) */
#define K_RIGHT 0xae
#define K_LEFT  0xac
#define K_UP    0xad
#define K_DOWN  0xaf
#define K_STRL  0xa0
#define K_STRR  0xa1
#define K_USE   0xa2
#define K_FIRE  0xa3
#define K_SHIFT (0x80+0x36)
#define K_ALT   (0x80+0x38)
#define F(x)    (0x80+(x))

/* Scancode (Satz 1) -> Doom-Taste, 0 = ignorieren */
static const unsigned char ScanToDoom[0x59] = {
/*00*/ 0, 27, '1','2','3','4','5','6','7','8','9','0','-','=', 0x7f, 9,
/*10*/ 'q','w','e','r','t','y','u','i','o','p','[',']', 13, K_FIRE, 'a','s',
/*20*/ 'd','f','g','h','j','k','l',';','\'','`', K_SHIFT,'\\','z','x','c','v',
/*30*/ 'b','n','m', K_STRL, K_STRR, '/', K_SHIFT, '*', K_ALT, K_USE, F(0x3a),
       F(0x3b),F(0x3c),F(0x3d),F(0x3e),F(0x3f),
/*40*/ F(0x40),F(0x41),F(0x42),F(0x43),F(0x44), F(0x45), F(0x46), F(0x47),
       K_UP, F(0x49), '-', K_LEFT, 0, K_RIGHT, '+', F(0x4f),
/*50*/ K_DOWN, F(0x51), F(0x52), F(0x53), 0, 0, 0, F(0x57), F(0x58)
};

static int Translate(unsigned char sc)
{
    unsigned char code = (unsigned char) (sc & 0x7F);
    int k;
    if (code >= sizeof(ScanToDoom)) return 0;
    k = ScanToDoom[code];
#if LAYOUT_DE
    if (code == 0x15) k = 'z';                 /* QWERTZ */
    if (code == 0x2C) k = 'y';
    if (code == 0x1B) k = '=';                 /* V5: Taste "+ * ~" = Doom "=" */
    if (code == 0x35) k = '-';                 /* V5: Taste "- _"   = Doom "-" */
#endif
    if (code == 0x4E) k = '=';                 /* V5: Ziffernblock + = Doom "=" */
    return k;
}

static void KbdInstall(void)
{
    if (OldInt9 == 0)
    {
        OldInt9 = _dos_getvect(9);
        _dos_setvect(9, KbdIsr);
    }
}

static void KbdRemove(void)
{
    if (OldInt9 != 0)
    {
        _dos_setvect(9, OldInt9);
        OldInt9 = 0;
    }
}

/* ---------------------------------------------------------------- Grafik */
static void SetMode(unsigned char m)
{
    union REGS r;
    r.h.ah = 0x00; r.h.al = m;
    int86(0x10, &r, &r);
}

/* bei jedem Programmende (auch ABORT/exit) Textmodus und Tastatur zurueck */
static void DoomCleanup(void)
{
    if (Active)
    {
        KbdRemove();
        SetMode(0x03);
        Active = 0;
    }
}

/* V6: Zeilen 0..HalfRows-1 im Datenstrom halbiert (siehe DGC_MODE) */
static unsigned HalfRows = 0;
static unsigned PackFmt = 0;      /* Version 4: 0 = Paare der Reihe nach, 1 = a,c,b,d */

/* gepackte Bytes ab Stromposition s nach A000 schreiben, halbe Zeilen
   dabei verdoppeln (ein Wort = zwei gleiche Pixel) */
static void PutPacked(unsigned s, BYTE *p, unsigned n)
{
    unsigned split = HalfRows * 160u;
    unsigned row, col, cnt, b;
    unsigned short far *w;

    while (n > 0 && s < split)
    {
        row = s / 160u;
        col = s % 160u;
        cnt = 160u - col;
        if (cnt > n) cnt = n;
        w = (unsigned short far *) MK_FP(0xA000, row * 320u + col * 2u);
        n -= cnt;
        s += cnt;
        if (PackFmt == 1)
        {
            /* Version 4: Gruppen zu 4 Bytes a,c,b,d. Bloecke (504) und Zeilen
               (160) beginnen auf 4er-Grenzen, Gruppen werden nie geteilt. */
            while (cnt >= 4)
            {
                b = p[0]; w[0] = (unsigned short) (b | (b << 8));
                b = p[2]; w[1] = (unsigned short) (b | (b << 8));
                b = p[1]; w[2] = (unsigned short) (b | (b << 8));
                b = p[3]; w[3] = (unsigned short) (b | (b << 8));
                w += 4;
                p += 4;
                cnt -= 4;
            }
        }
        while (cnt--)
        {
            b = *p++;
            *w++ = (unsigned short) (b | (b << 8));
        }
    }
    if (n > 0)
    {
        unsigned dst = s - split + HalfRows * 320u;
        if ((unsigned long) dst + n <= 64000UL)
            _fmemcpy(MK_FP(0xA000, dst), (void far *) p, n);
    }
}

/* ---------------------------------------------------------------- Befehl */
PUBLIC VOID SpDoom()
{
    BUFFER_DECLARATIONS;
    int Size = Tbuf[0] + Tbuf[1] * 256;        /* Bytes ab Tbuf[2] (Befehlsbyte) */
    int sub = Tbuf[3];
    static int registered = 0;

    INIT_BUFFERS;

    switch (sub)
    {
    case DGC_INIT:
        if (!registered) { atexit(DoomCleanup); registered = 1; }
        SetMode(0x13);
        KbdInstall();
        HalfRows = 0;
        PackFmt = 0;
        Active = 1;
        PUT_BYTE(SP_SUCCESS);
        break;

    case DGC_PALETTE:
    {
        int first = Tbuf[4], count = Tbuf[5], i;
        BYTE *p = &Tbuf[6];
        if (count == 0) count = 256;
        outp(0x3C8, first);
        for (i = 0; i < count * 3; i++)
            outp(0x3C9, p[i] & 63);
        PUT_BYTE(SP_SUCCESS);
        break;
    }

    case DGC_BLOCK:
    {
        unsigned off = (unsigned) Tbuf[4] | ((unsigned) Tbuf[5] << 8);
        int n = Size - 4;
        if (n > 0)
        {
            if (HalfRows > 0)                  /* V6: -lowres */
                PutPacked(off, &Tbuf[6], (unsigned) n);
            else if ((unsigned long) off + (unsigned) n <= 64000UL)
                _fmemcpy(MK_FP(0xA000, off), (void far *) &Tbuf[6], (unsigned) n);
        }
        PUT_BYTE(SP_SUCCESS);
        break;
    }

    case DGC_KEYS:
    {
        static int extended = 0;
        BYTE *countp;
        int n = 0, k;
        unsigned char sc;
        PUT_BYTE(SP_SUCCESS);
        countp = OutBuf;
        PUT_BYTE(0);
        while (ScanTail != ScanHead && n < 200)
        {
            sc = ScanBuf[ScanTail];
            ScanTail = (unsigned char) (ScanTail + 1);
            if (sc == 0xE0) { extended = 1; continue; }
            if (sc == 0xE1) { continue; }          /* Pause-Taste: ignorieren */
            if (extended && (sc & 0x7F) == 0x2A) { extended = 0; continue; }  /* Phantom-Shift */
            extended = 0;
            k = Translate(sc);
            if (k == 0) continue;
            PUT_BYTE((sc & 0x80) ? 0 : 1);          /* 1 = gedrueckt */
            PUT_BYTE(k);
            n++;
        }
        *countp = (BYTE) n;
        break;
    }

    case DGC_MODE:                             /* V6 */
        HalfRows = Tbuf[4];
        if (HalfRows > 200) HalfRows = 0;
        PackFmt = (Size >= 4) ? Tbuf[5] : 0;    /* Version 4 */
        if (PackFmt > 1) PackFmt = 0;
        PUT_BYTE(SP_SUCCESS);
        break;

    case DGC_DONE:
        DoomCleanup();
        PUT_BYTE(SP_SUCCESS);
        break;

    default:
        PUT_BYTE(SP_UNIMPLEMENTED);
        break;
    }
    REPLY;
}
