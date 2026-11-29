/* COMPAT.C - Ersatz fuer Funktionen, die im INMOS D7214 fehlen (Version 1). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "COMPAT.H"

int strcasecmp(const char *a, const char *b)
{
    int ca, cb;
    do {
        ca = toupper((unsigned char) *a++);
        cb = toupper((unsigned char) *b++);
    } while (ca == cb && ca != 0);
    return ca - cb;
}

int strncasecmp(const char *a, const char *b, size_t n)
{
    int ca = 0, cb = 0;
    while (n-- > 0) {
        ca = toupper((unsigned char) *a++);
        cb = toupper((unsigned char) *b++);
        if (ca != cb || ca == 0) break;
    }
    return ca - cb;
}

char *strdup(const char *s)
{
    char *p = malloc(strlen(s) + 1);
    if (p != NULL) strcpy(p, s);
    return p;
}

/* Verzeichnisse anlegen geht ueber iserver nicht (nur fuer Spielstaende
   in Unterordnern benutzt) -> Fehler melden, Doom nutzt dann das aktuelle. */
int mkdir(const char *path, int mode)
{
    (void) path; (void) mode;
    return -1;
}

/* vsnprintf ueber vsprintf in einen grossen Zwischenpuffer. Doom-Texte sind
   kurz; laengere Ausgaben als COMPAT_BUF werden abgeschnitten.
   Achtung: laeuft der Zwischenpuffer ueber, ist der Speicher beschaedigt -
   daher 4 KB, deutlich mehr als jede Doom-Meldung. */
#define COMPAT_BUF 4096
static char compat_buf[COMPAT_BUF];

int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap)
{
    int len = vsprintf(compat_buf, fmt, ap);
    if (n > 0) {
        size_t c = (size_t) len < n - 1 ? (size_t) len : n - 1;
        memcpy(buf, compat_buf, c);
        buf[c] = '\0';
    }
    return len;
}

int snprintf(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(buf, n, fmt, ap);
    va_end(ap);
    return r;
}
