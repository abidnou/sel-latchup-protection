/* syscalls.c - minimal newlib stubs (printf goes to the UART through _write() in main.c) */
#include <sys/stat.h>
#include <errno.h>
#include <stdint.h>
extern uint32_t end;                         /* end of .bss, from the linker script */
static char *heap = (char *)&end;
void *_sbrk(int incr) { char *p = heap; heap += incr; return p; }
int _close(int f)                  { (void)f; return -1; }
int _fstat(int f, struct stat *s)  { (void)f; s->st_mode = S_IFCHR; return 0; }
int _isatty(int f)                 { (void)f; return 1; }
int _lseek(int f, int p, int d)    { (void)f; (void)p; (void)d; return 0; }
int _read(int f, char *b, int n)   { (void)f; (void)b; (void)n; return 0; }
int _getpid(void)                  { return 1; }
int _kill(int p, int s)            { (void)p; (void)s; errno = EINVAL; return -1; }
void _exit(int s)                  { (void)s; for (;;) { } }
