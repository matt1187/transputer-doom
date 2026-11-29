/* DRAWINT.H - Schleifen im internen RAM (DRAWINT.C), V17 2026-11-27
   V19: Low-Detail-Schleifen (di_collow, di_spanlow, DI_Mode), di_wpk */
#ifndef DRAWINT_H
#define DRAWINT_H

extern int *di_wp;      /* 0 = C-Schleifen (-nointram) */
extern int *di_wpk;     /* V19: W fuer PackFrame, 0 = C */

/* V19: 0 = C-Schleifen (Highres-Modus oder -nointram) */
extern void (*di_collow)(unsigned char *, unsigned char *, unsigned char *,
                         int, int, int);
extern void (*di_spanlow)(unsigned char *, unsigned char *, unsigned char *,
                          unsigned int, unsigned int, int);

void DI_Column(unsigned char *dest, unsigned char *source, unsigned char *cmap,
               int frac, int fracstep, int count);
void DI_Span(unsigned char *dest, unsigned char *source, unsigned char *cmap,
             unsigned int position, unsigned int step, int count);
void DI_Setup(int on);
void DI_Mode(int low);   /* V19: aus R_ExecuteSetViewSize */
void DI_Addr(unsigned int *a);   /* V19: a[8] */

#endif
