/* ============================================================================
 * NexusOS - PS/2 Mouse Driver
 * ============================================================================ */

#ifndef MOUSE_H
#define MOUSE_H

#include "../kernel/types.h"

/* Mouse event structure */
typedef struct {
    int32_t x;                          /* Absolute cursor X */
    int32_t y;                          /* Absolute cursor Y */
    int32_t dx;                         /* Relative X movement */
    int32_t dy;                         /* Relative Y movement */
    bool    left_button;
    bool    right_button;
    bool    middle_button;
} mouse_state_t;

void mouse_init(uint32_t screen_width, uint32_t screen_height);
mouse_state_t mouse_get_state(void);
bool mouse_has_update(void);
void mouse_clear_update(void);

#endif /* MOUSE_H */
