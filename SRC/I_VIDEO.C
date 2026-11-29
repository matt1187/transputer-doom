/* I_VIDEO.C - Grafik fuer den Transputer-Port (ersetzt doomgenerics i_video.c).
   Version 1, 2026-11-23. V3: DG_Init() wird hier aufgerufen.
   V6, 2026-11-24:
     - -lowres schaltet Doom in den Low-Detail-Modus (wie F5 im Spiel). Im
       Low-Detail-Modus rechnet Doom im 3D-Bild nur jede zweite Spalte und
       zeichnet Pixelpaare. I_FinishUpdate sendet diese Zeilen dann halbiert
       (DG_DrawFrame8 mit halfrows), DOOMHOST verdoppelt sie wieder.
       Nicht halbiert: Statusleiste, Menue, Automap und alle Bilder ausserhalb
       des Spiels (Titel, Zwischenbilder) - die haben volle Aufloesung.
     - -ttimer schaltet die Zeitmessung in DG_TRANS.C ein.
   V8, 2026-11-24: -tprof startet den Profiler (DG_ProfStart, DG_TRANS.C).
   V11, 2026-11-25: startet immer den Waechter (DG_WatchStart).
   V17, 2026-11-27: schaltet die Schleifen im internen RAM ein (DRAWINT.C,
       DI_Setup); -nointram laesst die alten C-Schleifen laufen.
   V10, 2026-11-25: meldet die Zeilen des 3D-Bildes (DG_MarkRows) und
       schaltet den Profiler nur im Level ohne Menue scharf (DG_SetProfGate).
     - I_ShutdownGraphics wird jetzt mit I_AtExit angemeldet, damit DG_Done
       beim Beenden laeuft (Textmodus, Ausgabe der -ttimer-Messung).

   Warum neu geschrieben: Das Original rechnet jedes Bild in ein 32-Bit-
   Farbbild (DG_ScreenBuffer, Standard 640x400 = 1 MB) um. Auf der Hema-
   Karte (2 MB) ist das nicht tragbar, und der Link waere 4x so belastet.
   Hier geht das 8-Bit-Bild (Palettenindizes) direkt an DG_DrawFrame8,
   die Palette separat an DG_SetPalette (beides in DG_TRANS.C).
   Alle oeffentlichen Funktionen/Variablen des Originals bleiben erhalten.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "CONFIG.H"
#include "V_VIDEO.H"
#include "M_ARGV.H"
#include "D_EVENT.H"
#include "D_MAIN.H"
#include "I_VIDEO.H"
#include "I_SYSTEM.H"
#include "Z_ZONE.H"
#include "TABLES.H"
#include "DOOMKEYS.H"
#include "DOOMGEN.H"
#include "DRAWINT.H"     /* V17 */
#include "DG_TRANS.H"
#include "DOOMSTAT.H"

/* V6: aus R_MAIN.C / M_MENU.C (Deklaration hier, um R_MAIN.H nicht ganz
   einzubinden) */
extern int detailshift;
extern int viewwindowy;
extern int viewheight;
extern int detailLevel;
extern int screenblocks;
void R_SetViewSize(int blocks, int detail);

int fb_scaling = 1;
int usemouse = 0;

void I_GetEvent(void);
void I_InitInput(void);
void DG_Done(void);

/* Bild, in das Doom zeichnet */
byte *I_VideoBuffer = NULL;

boolean screensaver_mode = false;
boolean screenvisible;

float mouse_acceleration = 2.0f;
int mouse_threshold = 10;

int usegamma = 0;

/* aktuelle Palette (nach Gamma), fuer I_GetPaletteIndex */
static byte cur_palette[256 * 3];

void I_InitGraphics(void)
{
    DG_Init();          /* V3: hierher verlegt (vorher in doomgeneric_Create) */
    I_VideoBuffer = (byte *) Z_Malloc(SCREENWIDTH * SCREENHEIGHT, PU_STATIC, NULL);
    memset(I_VideoBuffer, 0, SCREENWIDTH * SCREENHEIGHT);
    screenvisible = true;
    printf("I_InitGraphics: 320x200, 8 Bit, Ausgabe ueber DOOMHOST\n");
    I_InitInput();

    /* V6 */
    I_AtExit(I_ShutdownGraphics, true);
    if (M_CheckParm("-lowres") > 0)
    {
        detailLevel = 1;
        R_SetViewSize(screenblocks, detailLevel);
        printf("I_InitGraphics: -lowres (Low Detail, halbierte Uebertragung)\n");
    }
    if (M_CheckParm("-nointram") > 0)      /* V17 */
    {
        DI_Setup(0);
        printf("I_InitGraphics: -nointram (Zeichenschleifen in C, externes RAM)\n");
    }
    else
        DI_Setup(1);
    if (M_CheckParm("-ttimer") > 0)
    {
        DG_SetTimerStats(1);
        printf("I_InitGraphics: -ttimer (Zeitmessung, Ausgabe beim Beenden)\n");
    }
    if (M_CheckParm("-tprof") > 0)          /* V8: Profiler */
    {
        DG_ProfStart();
        printf("I_InitGraphics: -tprof (Profiler, Ausgabe in TPROF.TXT)\n");
    }
    else
        DG_WatchStart(0);                   /* V11: Waechter immer */
}

void I_ShutdownGraphics(void)
{
    DG_Done();
}

void I_StartFrame(void)
{
}

void I_StartTic(void)
{
    I_GetEvent();
}

void I_UpdateNoBlit(void)
{
}

void I_FinishUpdate(void)
{
    int halfrows = 0;

    /* V6: im Spiel mit Low Detail nur das 3D-Bild halbiert senden */
    if (detailshift && gamestate == GS_LEVEL && !automapactive && !menuactive)
        halfrows = viewwindowy + viewheight;

    /* V10: 3D-Bild wird ohne V_MarkRect gezeichnet -> Zeilen selbst melden.
       Profiler nur im Level ohne Menue zaehlen lassen. */
    if (gamestate == GS_LEVEL)
        DG_MarkRows(viewwindowy, viewheight);
    DG_SetProfGate(gamestate == GS_LEVEL && !menuactive);
    DG_DrawFrame8(I_VideoBuffer, halfrows);
}

void I_ReadScreen(byte *scr)
{
    memcpy(scr, I_VideoBuffer, SCREENWIDTH * SCREENHEIGHT);
}

void I_SetPalette(byte *palette)
{
    int i;
    for (i = 0; i < 256 * 3; i++)
        cur_palette[i] = gammatable[usegamma][palette[i]];
    DG_SetPalette(cur_palette);
}

/* naechstgelegener Palettenindex zu einer RGB-Farbe */
int I_GetPaletteIndex(int r, int g, int b)
{
    int best = 0, best_diff = INT_MAX, diff, i;
    for (i = 0; i < 256; ++i)
    {
        int dr = r - cur_palette[i * 3];
        int dg = g - cur_palette[i * 3 + 1];
        int db = b - cur_palette[i * 3 + 2];
        diff = dr * dr + dg * dg + db * db;
        if (diff < best_diff)
        {
            best = i;
            best_diff = diff;
            if (diff == 0) break;
        }
    }
    return best;
}

void I_BeginRead(void) { }
void I_EndRead(void) { }
void I_SetWindowTitle(char *title) { DG_SetWindowTitle(title); }
void I_GraphicsCheckCommandLine(void) { }
void I_SetGrabMouseCallback(grabmouse_callback_t func) { (void) func; }
void I_EnableLoadingDisk(void) { }
void I_BindVideoVariables(void) { }
void I_DisplayFPSDots(boolean dots_on) { (void) dots_on; }
void I_CheckIsScreensaver(void) { }
