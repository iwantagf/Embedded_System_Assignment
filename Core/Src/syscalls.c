#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>

extern uint8_t _end;

static uint8_t *g_heap_ptr = &_end;

void *_sbrk(int incr) {
    uint8_t *prev = g_heap_ptr;
    uint8_t *next = g_heap_ptr + incr;
    uint8_t *sp;

    __asm__ volatile("mov %0, sp" : "=r"(sp));
    if (next >= sp) {
        errno = ENOMEM;
        return (void *)-1;
    }

    g_heap_ptr = next;
    return (void *)prev;
}

int _write(int file, char *ptr, int len) {
    (void)file;
    (void)ptr;
    return len;
}

int _read(int file, char *ptr, int len) {
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

int _close(int file) {
    (void)file;
    return -1;
}

int _fstat(int file, struct stat *st) {
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file) {
    (void)file;
    return 1;
}

int _lseek(int file, int ptr, int dir) {
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

int _kill(int pid, int sig) {
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

int _getpid(void) {
    return 1;
}

void _exit(int status) {
    (void)status;
    while (1) {
        __asm__ volatile("bkpt #0");
    }
}
