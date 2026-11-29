#include <stdio.h>
#include <stdlib.h>

#include "M_ARGV.H"

#include "DOOMGEN.H"

pixel_t* DG_ScreenBuffer = NULL;

void M_FindResponseFile(void);
void D_DoomMain (void);


void doomgeneric_Create(int argc, char **argv)
{
	/* save arguments */
    myargc = argc;
    myargv = argv;

	M_FindResponseFile();

	/* INMOS: kein DG_ScreenBuffer (wuerde 1 MB belegen); I_VIDEO.C sendet
	   das 8-Bit-Bild direkt */

	/* V3: DG_Init() erst in I_InitGraphics (I_VIDEO.C), damit Doom seine
	   Startmeldungen noch im Textmodus ausgibt */

	D_DoomMain ();
}

