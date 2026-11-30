/* Link stubs for the RNC harness: bflib_dernc.c/bflib_fileio.c call these from bflib_basics.c, which also pulls
 * in SDL message boxes and the game's logging. Logging is a no-op (as in upstream's tests/save stubs);
 * lword() is a verbatim copy of src/bflib_basics.c's (the decoder's 16-bit little-endian read). */
#include <stdarg.h>
#include <stdint.h>

unsigned long lword(unsigned char *p)
{
    unsigned long n = p[1];
    n = (n << 8) + p[0];
    return n;
}

int LbErrorLog(const char *format, ...) { (void)format; return 0; }
int LbWarnLog(const char *format, ...) { (void)format; return 0; }
int LbJustLog(const char *format, ...) { (void)format; return 0; }
uint32_t get_gameturn(void) { return 0; } /* GameTurn, src/globals.h */
