/*
 * Minimal newlib system calls for bare-metal STM32.
 *
 * Replaces the stubs from --specs=nosys.specs (which work but print a
 * "not implemented" linker warning each).
 *  - _sbrk hands out heap memory and refuses to grow into the stack.
 *  - _write sends stdout/stderr (std::cout, printf, Cadmium's loggers) over
 *    SEGGER RTT: a ring buffer in RAM that the debug probe reads. probe-rs run
 *    finds it through the _SEGGER_RTT symbol and prints it, no wiring needed.
 *    With no probe attached, output that doesn't fit is dropped (never blocks),
 *    unless the host switches the channel to blocking mode.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

extern char end;             /* start of the heap (linker script) */
extern char _estack;         /* top of RAM (linker script) */
extern char _Min_Stack_Size; /* reserved stack size; its address is the value */

void* _sbrk(ptrdiff_t increment) {
    static char* heapEnd = NULL;
    if (heapEnd == NULL) {
        heapEnd = &end;
    }
    char* const limit = &_estack - (uint32_t)&_Min_Stack_Size;
    if (heapEnd + increment > limit) {
        errno = ENOMEM;
        return (void*)-1;
    }
    char* const previous = heapEnd;
    heapEnd += increment;
    return previous;
}

/* ---------------------------------------------------------------------------
 * SEGGER RTT, one up channel (target -> host). Layout must match SEGGER's.
 * ------------------------------------------------------------------------- */

#ifndef RTT_BUFFER_SIZE
#define RTT_BUFFER_SIZE 16384 /* bytes; plenty of RAM, and logs are bursty */
#endif

#define RTT_MODE_MASK 3u
#define RTT_MODE_BLOCK_IF_FULL 2u

typedef struct {
    const char* name;
    char* buffer;
    unsigned size;
    volatile unsigned wrOff; /* written by the target */
    volatile unsigned rdOff; /* written by the host */
    volatile unsigned flags; /* mode, may be changed by the host */
} RttBuffer;

typedef struct {
    char id[16]; /* "SEGGER RTT" */
    int maxUpBuffers;
    int maxDownBuffers;
    RttBuffer up[1];
    RttBuffer down[1];
} RttControlBlock;

static char rttUpBuffer[RTT_BUFFER_SIZE];
static char rttDownBuffer[16];

__attribute__((used)) RttControlBlock _SEGGER_RTT = {
    "SEGGER RTT",
    1,
    1,
    {{"Terminal", rttUpBuffer, sizeof(rttUpBuffer), 0, 0, 0}},
    {{"Terminal", rttDownBuffer, sizeof(rttDownBuffer), 0, 0, 0}},
};

static void rttWrite(const char* data, unsigned len) {
    RttBuffer* const b = &_SEGGER_RTT.up[0];
    unsigned wr = b->wrOff;

    while (len > 0) {
        const unsigned rd = b->rdOff;
        const unsigned free = (rd > wr) ? rd - wr - 1 : b->size - (wr - rd) - 1;
        if (free == 0) {
            if ((b->flags & RTT_MODE_MASK) == RTT_MODE_BLOCK_IF_FULL) {
                continue; /* host asked for blocking: wait for it to read */
            }
            return; /* nobody reading: drop the rest */
        }

        unsigned chunk = len;
        if (chunk > free) {
            chunk = free;
        }
        if (chunk > b->size - wr) {
            chunk = b->size - wr; /* up to the end of the ring; wrap next time */
        }

        memcpy(&b->buffer[wr], data, chunk);
        wr += chunk;
        if (wr == b->size) {
            wr = 0;
        }
        data += chunk;
        len -= chunk;

        __asm volatile("dmb" ::: "memory"); /* data visible before the new offset */
        b->wrOff = wr;
    }
}

int _write(int file, const char* ptr, int len) {
    (void)file; /* stdout and stderr both go to RTT channel 0 */
    if (len > 0) {
        rttWrite(ptr, (unsigned)len);
    }
    return len;
}

int _read(int file, char* ptr, int len) {
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

int _close(int file) {
    (void)file;
    return -1;
}

int _fstat(int file, struct stat* st) {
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

int _open(const char* name, int flags, int mode) {
    (void)name;
    (void)flags;
    (void)mode;
    errno = ENOSYS;
    return -1;
}

int _getpid(void) {
    return 1;
}

int _kill(int pid, int sig) {
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

int _getentropy(void* buffer, size_t length) {
    (void)buffer;
    (void)length;
    errno = ENOSYS;
    return -1;
}

void _exit(int status) {
    (void)status;
    for (;;) {
        __asm volatile("bkpt #0"); /* halt here if a debugger is attached */
    }
}
