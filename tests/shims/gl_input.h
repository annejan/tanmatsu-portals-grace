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

#define GL_INPUT_PAD_A       (1u << 0)
#define GL_INPUT_PAD_B       (1u << 1)
#define GL_INPUT_PAD_X       (1u << 2)
#define GL_INPUT_PAD_Y       (1u << 3)
#define GL_INPUT_PAD_SELECT  (1u << 4)
#define GL_INPUT_PAD_START   (1u << 5)
#define GL_INPUT_PAD_L1      (1u << 6)
#define GL_INPUT_PAD_R1      (1u << 7)
#define GL_INPUT_PAD_L2      (1u << 8)
#define GL_INPUT_PAD_R2      (1u << 9)
#define GL_INPUT_PAD_L3      (1u << 10)
#define GL_INPUT_PAD_R3      (1u << 11)
#define GL_INPUT_PAD_HOME    (1u << 12)
#define GL_INPUT_PAD_UP      (1u << 13)
#define GL_INPUT_PAD_DOWN    (1u << 14)
#define GL_INPUT_PAD_LEFT    (1u << 15)
#define GL_INPUT_PAD_RIGHT   (1u << 16)
#define GL_INPUT_PAD_BUTTONS 17

typedef struct {
    bool     connected;
    uint32_t buttons;
    uint8_t  presses[GL_INPUT_PAD_BUTTONS];
    int8_t   lx, ly;
    int8_t   rx, ry;
    uint8_t  lt, rt;
    uint16_t vid, pid;
} gl_input_gamepad_t;

esp_err_t bsp_input_inject_event(bsp_input_event_t* event);

esp_err_t gl_input_read_navigation_key(bsp_input_navigation_key_t key, bool* out_state);
esp_err_t gl_input_read_scancode(bsp_input_scancode_t key, bool* out_state);
