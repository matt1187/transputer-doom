/* COMPAT.H - Funktionen, die Doom erwartet, die INMOS-C-Bibliothek aber nicht hat.
   Umsetzung in COMPAT.C. Wird von DOOMTYPE.H eingebunden. */
#ifndef __compat_h
#define __compat_h
#include <stdarg.h>
#include <stddef.h>
int   strcasecmp(const char *a, const char *b);
int   strncasecmp(const char *a, const char *b, size_t n);
char *strdup(const char *s);
int   mkdir(const char *path, int mode);   /* gibt es ueber iserver nicht: -1 */
int   snprintf(char *buf, size_t n, const char *fmt, ...);
int   vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
#endif
