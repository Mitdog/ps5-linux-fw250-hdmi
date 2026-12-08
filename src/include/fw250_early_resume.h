#ifndef FW250_EARLY_RESUME_H
#define FW250_EARLY_RESUME_H
#include <stddef.h>
#include <stdint.h>
#define FW250_RESUME_STAGE_OFF 0x50000ULL
/* Store boot arguments inside the same mapped 16 KiB kernel-text page as the stage. */
#define FW250_STAGED_ARGS_OFF 0x3F00ULL
int fw250_get_staged_args_0250(void *dst, size_t capacity);
uint64_t fw250_marker_address(void);
int fw250_early_resume_install(void);
int fw250_early_resume_restore(void);
#endif
