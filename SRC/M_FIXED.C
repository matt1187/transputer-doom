/* */
/* Copyright(C) 1993-1996 Id Software, Inc. */
/* Copyright(C) 2005-2014 Simon Howard */
/* */
/* This program is free software; you can redistribute it and/or */
/* modify it under the terms of the GNU General Public License */
/* as published by the Free Software Foundation; either version 2 */
/* of the License, or (at your option) any later version. */
/* */
/* This program is distributed in the hope that it will be useful, */
/* but WITHOUT ANY WARRANTY; without even the implied warranty of */
/* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the */
/* GNU General Public License for more details. */
/* */
/* DESCRIPTION: */
/*	Fixed point implementation. */
/* */



#include <stdlib.h>
#include <limits.h>

#include "DOOMTYPE.H"
#include "I_SYSTEM.H"

#include "M_FIXED.H"




/* Fixme. __USE_C_FIXED__ or something. */

fixed_t
FixedMul
( fixed_t	a,
  fixed_t	b )
{
    /* INMOS: kein 64-Bit-Typ. 32x32->64 Bit aus vier 16x16-Produkten,
       Ergebnis = Bits 16..47 des vorzeichenbehafteten Produkts, also
       genau ((int64) a * b) >> 16 wie im Original. */
    /* V10: T414-Befehl lmul (32x32 -> 64 Bit, vorzeichenlos):
       A = low(B*A + C), B = high. Geladen: ld 0 (C), ld b (B), ld a (A).
       Danach oberes Wort fuer negative Faktoren korrigieren.
       Geprueft mit ASMTEST.C gegen die V1-Fassung (0 Fehler / 20000). */
    unsigned int lo, hi;
    __asm
    {
        ld 0;
        ld b;
        ld a;
        lmul;
        st lo;
        st hi;
    }
    if (a < 0) hi -= (unsigned int) b;
    if (b < 0) hi -= (unsigned int) a;
    /* V20: (hi << 16) | (lo >> 16) mit einem lshr statt shl + shr + or.
       Geladen: ld hi (C), ld lo (B), ldc 16 (A); lshr -> A = Bits 16..47 */
    __asm
    {
        ld hi;
        ld lo;
        ldc 16;
        lshr;
        st lo;
    }
    return (fixed_t) lo;
}



/* */
/* FixedDiv, C version. */
/* */

fixed_t FixedDiv(fixed_t a, fixed_t b)
{
    if ((abs(a) >> 14) >= abs(b))
    {
	return (a^b) < 0 ? INT_MIN : INT_MAX;
    }
    else
    {
	/* INMOS: ((int64) a << 16) / b ohne 64-Bit-Typ. Ganzzahliger Teil
	   per Division, die 16 Nachkommabits per schriftlicher Division.
	   Rundung wie C99: Richtung 0. */
	/* V10: T414-Befehl ldiv: (C:B) / A -> A = Quotient. Dividend ist
	   ua << 16 als 64 Bit (hi:lo). Die Abfrage oben garantiert hi < ub,
	   also kein Ueberlauf. Geprueft mit ASMTEST.C (0 Fehler / 20000). */
	unsigned int ua, ub, hi, lo, q;
	int neg = (a < 0) != (b < 0);

	ua = a < 0 ? 0u - (unsigned int) a : (unsigned int) a;
	ub = b < 0 ? 0u - (unsigned int) b : (unsigned int) b;
	/* V11: Ueberlauf-Schutz fuer ldiv (hi < ub noetig, sonst setzt der
	   T414 das Error-Flag). Die abs()-Abfrage oben versagt bei
	   a = INT_MIN (abs liefert dann eine negative Zahl). */
	if ((ua >> 14) >= ub)
	    return neg ? INT_MIN : INT_MAX;
	hi = ua >> 16;
	lo = ua << 16;
	__asm
	{
	    ld hi;
	    ld lo;
	    ld ub;
	    ldiv;
	    st q;
	}
	return neg ? (fixed_t) (0u - q) : (fixed_t) q;
    }
}

