#pragma once
// Host stand-in: the key and mouse reads input.c makes. The real
// gl_input.h sits beside the badge's FreeRTOS headers and pulls those in.
#include <stdbool.h>
#include <stdint.h>
#include "bsp/input.h"

typedef struct {
    bool     connected;
    uint8_t  buttons;
    uint8_t  presses[3];
    int32_t  x;
    int32_t  y;
    int32_t  wheel;
} gl_input_mouse_t;

esp_err_t gl_input_read_navigation_key(bsp_input_navigation_key_t key, bool* out_state);
esp_err_t gl_input_read_scancode(bsp_input_scancode_t key, bool* out_state);
