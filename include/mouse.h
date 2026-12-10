#ifndef NOVA_MOUSE_H
#define NOVA_MOUSE_H
#include <stdint.h>
typedef struct {
    int32_t x;
    int32_t y;
    uint8_t buttons;
} mouse_state_t;
void ps2_mouse_init(void);
void ps2_mouse_get_state(mouse_state_t *state);
#endif
