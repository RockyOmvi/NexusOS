/* ============================================================================
 * NexusOS - System Call Interface
 * ============================================================================
 * Provides int 0x80 syscall handler. User programs call these to request
 * kernel services (write, read, allocate memory, draw to screen, etc.)
 * ============================================================================ */

#ifndef SYSCALL_H
#define SYSCALL_H

#include "types.h"

/* Syscall numbers */
#define SYS_EXIT        0
#define SYS_WRITE       1   /* write(fd, buf, len) -> bytes written */
#define SYS_READ        2   /* read(fd, buf, len) -> bytes read */
#define SYS_MALLOC      3   /* malloc(size) -> ptr */
#define SYS_FREE        4   /* free(ptr) */
#define SYS_GETTIME     5   /* gettime() -> ticks */
#define SYS_DRAW_PIXEL  6   /* draw_pixel(x, y, color) */
#define SYS_DRAW_RECT   7   /* draw_rect(x, y, w_h_packed, color) */
#define SYS_DRAW_TEXT   8   /* draw_text(x, y, str, color) */
#define SYS_OPEN        9   /* open(filename) -> fd */
#define SYS_CLOSE      10   /* close(fd) */
#define SYS_CREATE     11   /* create(filename, data, size) -> fd */
#define SYS_FSIZE      12   /* fsize(fd) -> size */
#define SYS_EXEC       13   /* exec(filename) -> result */
#define SYS_SLEEP      14   /* sleep(ms) */
#define SYS_GETPID     15   /* getpid() -> pid */
#define SYSCALL_COUNT  16

/* Initialize syscall handler (registers int 0x80) */
void syscall_init(void);

/* The actual interrupt handler called from assembly */
void syscall_handler(registers_t* regs);

#endif /* SYSCALL_H */
