/* DG_TRANS.H - Schnittstelle Doom <-> PC (DOOMHOST.EXE) ueber den iserver-Link.
   Version 1, 2026-11-23. V6 (2026-11-24): DGC_MODE fuer -lowres, -ttimer.

   Alle Befehle laufen als iserver-Pakete mit dem eigenen Befehlsbyte
   SP_DOOM (200), das der normale iserver nicht kennt - nur DOOMHOST.EXE.
   Paket = [200][Unterbefehl][Daten...], hoechstens 510 Bytes, gerade Laenge.

   Unterbefehl              Daten zum PC                      Antwort
   DGC_INIT     1           -                                 [0]
   DGC_PALETTE  2           [erster Index][Anzahl][R,G,B..]   [0]
                            (Farben 0..63, VGA-DAC)
   DGC_BLOCK    3           [Offset lo][Offset hi][Bytes..]   [0]
                            (Bildspeicher 320x200, ab Offset)
   DGC_KEYS     4           -                                 [0][n][gedrueckt,Taste]*n
   DGC_DONE     5           -                                 [0]
   DGC_MODE     6           [halbe Zeilen 0..200]             [0]
                            V6: Zeilen 0..n-1 kommen mit 160 Bytes (jedes
                            zweite Pixel), der PC verdoppelt sie; Zeilen n..199
                            mit 320 Bytes. Der Offset in DGC_BLOCK zaehlt dann
                            in diesem gepackten Datenstrom. n=0: normal.
*/
#ifndef __dg_trans_h
#define __dg_trans_h

#define SP_DOOM       200
#define DGC_INIT      1
#define DGC_PALETTE   2
#define DGC_BLOCK     3
#define DGC_KEYS      4
#define DGC_DONE      5
#define DGC_MODE      6          /* V6 */

#define DG_BLOCKSIZE  504          /* Bildbytes je Paket: 2+2+504 = 508 <= 510 */

void DG_SetPalette(unsigned char *rgb768);    /* 256 x (R,G,B) 0..255 */
/* V6: halfrows > 0 -> Zeilen 0..halfrows-1 nur mit jedem zweiten Pixel senden */
void DG_DrawFrame8(unsigned char *screen, int halfrows);   /* 320*200 Bytes Palettenindex */
void DG_SetTimerStats(int on);                /* V6: -ttimer */
void DG_ProfStart(void);                      /* V8: -tprof */
void DG_SetProfGate(int on);                  /* V10 */
void DG_MarkRows(int y, int h);               /* V10 */
void DG_WatchStart(int profile);              /* V11: Waechter */

#endif
