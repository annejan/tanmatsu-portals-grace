#pragma once
// The keyboard, polled once a frame through the engine's remappable
// bindings (se_bindings), the gyroscope, a USB mouse and a USB gamepad.

#include <stdbool.h>
#include <stdint.h>
#include "bsp/input.h"

typedef enum {
    ACT_FORWARD = 0,
    ACT_BACK,
    ACT_LEFT,
    ACT_RIGHT,
    ACT_JUMP,
    ACT_BLUE,
    ACT_ORANGE,
    ACT_USE,
    ACT_LOOK_UP,
    ACT_LOOK_DOWN,
    ACT_LOOK_LEFT,
    ACT_LOOK_RIGHT,
    ACT_RESTART,
    ACT_GYRO,
    ACT_COUNT,
} action_t;

typedef struct {
    float fwd, strafe;   // -1 .. 1
    float dyaw, dpitch;  // radians to turn this frame: keys, gyro, mouse and gamepad
    bool  jump;          // held
    // Pressed this frame:
    bool  fire[2];
    bool  use;
    bool  restart;
    bool  gyro;
} input_frame_t;

void input_init(void);  // after the engine is up: loads the bindings
void input_poll(input_frame_t* out, float dt, bool gyro_on);
// Every key event while playing: catches a tap too quick for the poll.
void input_event(bsp_input_event_t const* ev);
// Forget what was held, so a key still down when a menu closes does not
// count as pressed again.
void input_resync(void);
// Once a frame: a gamepad's Start as Esc, and in a menu (`menus`) its
// d-pad, A and B as the cursor keys, Enter and Esc, put in the input queue.
void input_pad_events(bool menus);

char const* input_action_label(action_t a);
uint16_t    input_key(action_t a);
void        input_bind(action_t a, uint16_t sc);
void        input_reset_defaults(void);
// A key's name for the screen: "Q", "Space", "Up", ...
char const* input_key_name(uint16_t sc, char* buf, int cap);
