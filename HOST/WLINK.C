/*
 *  WLINK.C - B004-Link-Treiber fuer DOOMHOST (Open Watcom), ersetzt B004LINK.C.
 *  Version 1, 2026-11-23.
 *
 *  Gleiche Schnittstelle wie B004LINK.C aus dem iserver-Quellcode (D7214).
 *  Unterschied: Zeitueberschreitungen in echter Zeit (BIOS-Uhr, 18,2 Hz)
 *  statt 10000 Schleifendurchlaeufen. Das Original ist auf schnellen PCs
 *  zu ungeduldig ("timed out getting the request body").
 *  Timeout-Parameter: Zehntelsekunden wie im iserver (TIMEOUT = 10).
 *
 *  B004-Register: base+0 Eingang, +1 Ausgang, +2 Eingangsstatus,
 *  +3 Ausgangsstatus, +16 Reset/Error, +17 Analyse.
 */
#include <stdio.h>
#include <conio.h>
#include <i86.h>
#include "inmos.h"
#include "iserver.h"

#define NULL_LINK (-1)

extern volatile int DoomAbort;              /* DOOMVGA.C: Notausstieg Strg+Alt+Q */

PRIVATE LINK ActiveLink = NULL_LINK;
PRIVATE unsigned base, idr, odr, isr, osr, rst, err, ana;

PRIVATE unsigned long Ticks(void)
{
    return *(unsigned long far *) MK_FP(0x0040, 0x006C);
}

/* Zehntelsekunden -> BIOS-Ticks (mindestens 2) */
PRIVATE unsigned long ToTicks(int tenths)
{
    unsigned long t = ((unsigned long) tenths * 182UL + 99UL) / 100UL;
    return t < 2 ? 2 : t;
}

PUBLIC LINK OpenLink(char *Name)
{
    if (ActiveLink != NULL_LINK)
        return ER_LINK_CANT;
    if (Name == (char *) 0 || *Name == '\0')
        base = 0x150;
    else if (sscanf(Name, "#%x", &base) != 1 && sscanf(Name, "%x", &base) != 1)
        return ER_LINK_BAD;
    idr = base; odr = base + 1; isr = base + 2; osr = base + 3;
    rst = base + 16; err = base + 16; ana = base + 17;
    outp(isr, 0);                          /* Adapter-Interrupts aus */
    outp(osr, 0);
    ActiveLink = 1;
    return ActiveLink;
}

PUBLIC int CloseLink(LINK LinkId)
{
    if (LinkId != ActiveLink)
        return -1;
    ActiveLink = NULL_LINK;
    return TRUE;
}

PUBLIC int ReadLink(LINK LinkId, char *Buffer, unsigned int Count, int Timeout)
{
    unsigned int n;
    unsigned long t0, lim;
    unsigned spin;

    if (LinkId != ActiveLink) return -1;
    if (Count < 1) return -2;
    lim = ToTicks(Timeout);
    t0 = Ticks();
    for (n = 0; n < Count; n++)
    {
        spin = 0;
        while (!(inp(isr) & 1))
        {
            if (++spin == 0)                   /* nur gelegentlich auf die Uhr schauen */
            {
                if (DoomAbort) return ER_LINK_SOFT;
                if (Ticks() - t0 > lim) return (int) n;
            }
        }
        *Buffer++ = (char) inp(idr);
        t0 = Ticks();                          /* Zeit gilt je Byte, nicht je Block */
    }
    return (int) n;
}

PUBLIC int WriteLink(LINK LinkId, char *Buffer, unsigned int Count, int Timeout)
{
    unsigned int n;
    unsigned long t0, lim;
    unsigned spin;

    if (LinkId != ActiveLink) return -1;
    if (Count < 1) return -2;
    lim = ToTicks(Timeout);
    t0 = Ticks();
    for (n = 0; n < Count; n++)
    {
        spin = 0;
        while (!(inp(osr) & 1))
        {
            if (++spin == 0)
            {
                if (DoomAbort) return ER_LINK_SOFT;
                if (Ticks() - t0 > lim) return (int) n;
            }
        }
        outp(odr, (unsigned char) *Buffer++);
        t0 = Ticks();
    }
    return (int) n;
}

PUBLIC int ResetLink(LINK LinkId)
{
    int i;
    if (LinkId != ActiveLink) return -1;
    outp(ana, 0); delay(10);
    outp(rst, 0); delay(10);
    outp(rst, 1); delay(10);
    outp(rst, 0); delay(10);
    for (i = 0; i < 16 && (inp(isr) & 1); i++)   /* liegengebliebenes Byte verwerfen */
        (void) inp(idr);
    return 1;
}

PUBLIC int AnalyseLink(LINK LinkId)
{
    if (LinkId != ActiveLink) return -1;
    outp(ana, 0); delay(10);
    outp(ana, 1); delay(10);
    outp(rst, 1); delay(10);
    outp(rst, 0); delay(10);
    outp(ana, 0); delay(10);
    return 1;
}

PUBLIC int TestError(LINK LinkId)
{
    if (LinkId != ActiveLink) return -1;
    return (inp(err) & 1) ? 0 : 1;
}

PUBLIC int TestRead(LINK LinkId)
{
    if (LinkId != ActiveLink) return -1;
    return (inp(isr) & 1) ? 0 : 1;
}

PUBLIC int TestWrite(LINK LinkId)
{
    if (LinkId != ActiveLink) return -1;
    return (inp(osr) & 1) ? 0 : 1;
}
