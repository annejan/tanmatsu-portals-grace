#pragma once
// The player's settings, kept in NVS so they outlast a reboot. The key
// bindings are kept by the engine (se_bindings, same namespace).

#include <stdbool.h>

#define SETTINGS_NVS_NAMESPACE "portals"

void settings_load(void);

bool        settings_gyro(void);
void        settings_set_gyro(bool on);
int         settings_mouse_speed(void);  // a USB mouse's look speed, 1 .. 10 (input.c)
void        settings_set_mouse_speed(int speed);
int         settings_stick_speed(void);  // a gamepad's look speed, 1 .. 10 (input.c)
void        settings_set_stick_speed(int speed);
bool        settings_half_res(void);
void        settings_set_half_res(bool on);
bool        settings_music(void);  // music in play
bool        settings_menu_music(void);  // ... and on the title screen and the splashes (main.c)
void        settings_set_menu_music(bool on);
void        settings_set_music(bool on);
bool        settings_effects(void);
void        settings_set_effects(bool on);
bool        settings_voice(void);  // GLaDOS reads the story lines out
void        settings_set_voice(bool on);
bool        settings_leds(void);  // the portals on user LEDs A and B
void        settings_set_leds(bool on);
int         settings_portal_depth(void);
void        settings_set_portal_depth(int depth);
bool        settings_lifts(void);  // a lift from one chamber to the next, no stop (main.c)
void        settings_set_lifts(bool on);
bool        settings_ghosts(void);  // race the ghost of each chamber's best run (ghost.h)
void        settings_set_ghosts(bool on);
bool        settings_large_text(void);  // the game's own text larger and bolder (text.h)
void        settings_set_large_text(bool on);
bool        settings_frame_times(void);  // a recording's summary shows the frame rate in each chamber
void        settings_set_frame_times(bool on);
// The chamber play was last in, by its id ("" if none yet): Continue, on
// the title screen. Written only when it changes.
char const* settings_chamber(void);
void        settings_set_chamber(char const* id);
