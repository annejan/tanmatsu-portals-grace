// Host tests for main/input.c: the keyboard, the bindings and the
// gyroscope are stubbed, and the presses the game sees are checked. Built
// against tests/shims for the few ESP-IDF headers bsp/input.h wants.
// `make check`.

#include "../main/input.c"

static int s_fail;

#define CHECK(cond, ...)                                \
    do {                                                \
        if (!(cond)) {                                  \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                        \
            printf("\n");                               \
            s_fail++;                                   \
        }                                               \
    } while (0)

// --- Stubs --------------------------------------------------------------

static bool     s_down[0x200];  // scancodes held right now
static bool     s_nav_down[16];
static uint16_t s_bind[ACT_COUNT];

esp_err_t gl_input_read_scancode(bsp_input_scancode_t key, bool* out_state) {
    *out_state = s_down[key & 0x1ff];
    return ESP_OK;
}

esp_err_t gl_input_read_navigation_key(bsp_input_navigation_key_t key, bool* out_state) {
    *out_state = (unsigned)key < 16 && s_nav_down[key];
    return ESP_OK;
}

void se_bindings_init(se_bindings_config_t const* cfg) {
    for (int i = 0; i < cfg->count; i++) s_bind[cfg->defs[i].id] = cfg->defs[i].default_sc;
}

uint16_t se_bindings_get(int id) {
    return id >= 0 && id < ACT_COUNT ? s_bind[id] : 0;
}

void se_bindings_set(int id, uint16_t sc) {
    if (id >= 0 && id < ACT_COUNT && sc != 0) s_bind[id] = sc;
}

// The mouse: totals, as graceloader keeps them (gl_input.h).
static gl_input_mouse_t s_m;
static int              s_speed = 5;

esp_err_t gl_input_read_mouse(gl_input_mouse_t* out) {
    *out = s_m;
    return ESP_OK;
}

int settings_mouse_speed(void) {
    return s_speed;
}

// The gamepad, and the events input_pad_events puts in the queue.
static gl_input_gamepad_t s_p;
static int                s_stick = 5;
static bsp_input_event_t  s_ev[16];
static int                s_n_ev;

esp_err_t gl_input_read_gamepad(gl_input_gamepad_t* out) {
    *out = s_p;
    return ESP_OK;
}

int settings_stick_speed(void) {
    return s_stick;
}

esp_err_t bsp_input_inject_event(bsp_input_event_t* event) {
    if (s_n_ev < 16) s_ev[s_n_ev++] = *event;
    return ESP_OK;
}

esp_err_t bsp_orientation_enable_gyroscope(void) {
    return ESP_FAIL;
}

esp_err_t bsp_orientation_get(bool* gr, bool* ar, float* gx, float* gy, float* gz, float* ax, float* ay, float* az) {
    (void)gr, (void)ar, (void)gx, (void)gy, (void)gz, (void)ax, (void)ay, (void)az;
    return ESP_FAIL;
}

// --- Helpers ------------------------------------------------------------

static void key_event(uint16_t sc, bool down) {
    bsp_input_event_t ev      = {.type = INPUT_EVENT_TYPE_SCANCODE};
    ev.args_scancode.scancode = (bsp_input_scancode_t)(down ? sc : sc | BSP_INPUT_SCANCODE_RELEASE_MODIFIER);
    input_event(&ev);
}

static void nav_event(bsp_input_navigation_key_t key, bool down) {
    bsp_input_event_t ev     = {.type = INPUT_EVENT_TYPE_NAVIGATION};
    ev.args_navigation.key   = key;
    ev.args_navigation.state = down;
    input_event(&ev);
}

static input_frame_t poll(void) {
    input_frame_t f;
    input_poll(&f, 1.0f / 15.0f, false);
    return f;
}

// --- Tests --------------------------------------------------------------

// A key that goes down and up again between two frames still fires once.
static void test_tap_between_frames(void) {
    input_resync();
    CHECK(!poll().fire[0], "nothing pressed, yet a shot");
    key_event(BSP_INPUT_SCANCODE_Q, true);
    key_event(BSP_INPUT_SCANCODE_Q, false);  // never seen held by a poll
    CHECK(poll().fire[0], "a tap between two frames was lost");
    CHECK(!poll().fire[0], "one tap, two shots");
}

// Held across frames: one press, however many frames it stays down.
static void test_hold_fires_once(void) {
    input_resync();
    s_down[BSP_INPUT_SCANCODE_E] = true;
    key_event(BSP_INPUT_SCANCODE_E, true);
    input_frame_t f = poll();
    CHECK(f.fire[1] && !f.fire[0], "held E: orange %d blue %d", f.fire[1], f.fire[0]);
    for (int i = 0; i < 5; i++) CHECK(!poll().fire[1], "still held, frame %d: a second shot", i);
    s_down[BSP_INPUT_SCANCODE_E] = false;
    key_event(BSP_INPUT_SCANCODE_E, false);
    CHECK(!poll().fire[1], "a release fired");
    // Down and up and down again in one frame: still one press for the frame.
    key_event(BSP_INPUT_SCANCODE_E, true);
    key_event(BSP_INPUT_SCANCODE_E, false);
    key_event(BSP_INPUT_SCANCODE_E, true);
    s_down[BSP_INPUT_SCANCODE_E] = true;
    CHECK(poll().fire[1], "pressed twice in a frame: no shot");
    CHECK(!poll().fire[1], "pressed twice in a frame: shots in two frames");
    s_down[BSP_INPUT_SCANCODE_E] = false;
}

// Only the key the action is bound to; a rebinding moves the latch with it.
static void test_bindings(void) {
    input_resync();
    key_event(BSP_INPUT_SCANCODE_X, true);
    input_frame_t f = poll();
    CHECK(!f.fire[0] && !f.fire[1] && !f.use && !f.restart && !f.gyro, "an unbound key did something");
    input_bind(ACT_USE, BSP_INPUT_SCANCODE_X);
    key_event(BSP_INPUT_SCANCODE_X, true);
    CHECK(poll().use, "use, bound to X, missed a tap of X");
    key_event(BSP_INPUT_SCANCODE_F, true);
    CHECK(!poll().use, "F still uses after use moved to X");
    input_reset_defaults();
}

// The built-in keyboard's cursor keys come as navigation events; bound to
// the grey cursor scancodes, they latch like any key.
static void test_navigation_keys(void) {
    input_resync();
    input_bind(ACT_RESTART, BSP_INPUT_SCANCODE_ESCAPED_GREY_UP);
    nav_event(BSP_INPUT_NAVIGATION_KEY_UP, true);
    nav_event(BSP_INPUT_NAVIGATION_KEY_UP, false);
    CHECK(poll().restart, "a tap of the built-in up key, bound to restart, was lost");
    nav_event(BSP_INPUT_NAVIGATION_KEY_DOWN, true);
    CHECK(!poll().restart, "down restarted");
    input_reset_defaults();
}

// A resync -- after the menu, after a chamber loads -- forgets taps from
// before it, as it forgets keys held through it.
static void test_resync_clears(void) {
    input_resync();
    key_event(BSP_INPUT_SCANCODE_Q, true);
    input_resync();
    CHECK(!poll().fire[0], "a tap from before the resync fired after it");
    s_down[BSP_INPUT_SCANCODE_Q] = true;
    input_resync();
    CHECK(!poll().fire[0], "a key held through the resync fired");
    s_down[BSP_INPUT_SCANCODE_Q] = false;
}

// The mouse turns the view by what it moved since the last frame, and a
// click between two frames is a shot, once.
static void test_mouse(void) {
    s_m = (gl_input_mouse_t){.connected = true, .x = 1000, .y = -50};
    input_resync();
    input_frame_t f = poll();
    CHECK(f.dyaw == 0.0f && f.dpitch == 0.0f, "the mouse turned the view without moving");

    s_m.x += 100;
    s_m.y -= 20;
    f = poll();
    float const k = MOUSE_TURN * (float)s_speed;
    CHECK(fabsf(f.dyaw - 100 * k) < 1e-6f, "mouse right turned %f, not %f", f.dyaw, 100 * k);
    CHECK(fabsf(f.dpitch + 20 * k) < 1e-6f, "mouse forward pitched %f, not %f", f.dpitch, -20 * k);

    // Totals wrap: a step across INT32_MAX is still a small step.
    s_m.x = INT32_MAX - 2;
    poll();
    s_m.x = (int32_t)((uint32_t)INT32_MAX + 3u);
    f     = poll();
    CHECK(fabsf(f.dyaw - 5 * k) < 1e-6f, "a step across the wrap turned %f", f.dyaw);

    s_m.presses[0]++;  // left: down and up again between two frames
    f = poll();
    CHECK(f.fire[0] && !f.fire[1] && !f.use, "a left click did not fire blue only");
    CHECK(!poll().fire[0], "one left click fired twice");
    s_m.presses[1]++;
    s_m.presses[2]++;
    f = poll();
    CHECK(f.fire[1] && f.use && !f.fire[0], "right and middle did not fire orange and use");

    // What the mouse did in a menu is not played after it.
    s_m.presses[0]++;
    s_m.x += 500;
    input_resync();
    f = poll();
    CHECK(!f.fire[0] && f.dyaw == 0.0f, "a click or move from the menu came through");

    s_m.connected = false;
    s_m.x += 50;
    s_m.presses[0]++;
    f = poll();
    CHECK(!f.fire[0] && f.dyaw == 0.0f, "an unplugged mouse turned or fired");
    s_m = (gl_input_mouse_t){0};
    input_resync();
}

static void press(int bit) {
    for (int b = 0; b < GL_INPUT_PAD_BUTTONS; b++)
        if (bit & (1 << b)) s_p.presses[b]++;
}

// Sticks walk and look, past a dead zone; buttons and triggers fire once a
// press; A is a held jump, but not one held over from the menu.
static void test_gamepad(void) {
    s_p = (gl_input_gamepad_t){.connected = true};
    input_resync();
    input_frame_t f = poll();
    CHECK(f.fwd == 0.0f && f.strafe == 0.0f && f.dyaw == 0.0f, "a centred pad moved");

    s_p.ly = -127, s_p.lx = 127;
    f      = poll();
    CHECK(f.fwd == 1.0f && f.strafe == 1.0f, "full tilt walked %f, %f", f.fwd, f.strafe);
    s_p.ly = 20, s_p.lx = -20;  // inside the dead zone
    f      = poll();
    CHECK(f.fwd == 0.0f && f.strafe == 0.0f, "a stick at rest walked %f, %f", f.fwd, f.strafe);
    s_p.lx = s_p.ly = 0;

    s_p.rx = 127;
    f      = poll();
    float const want = PAD_TURN * (float)s_stick / 15.0f;
    CHECK(fabsf(f.dyaw - want) < 1e-5f, "full right turned %f, not %f", f.dyaw, want);
    s_p.rx = 0;

    press(GL_INPUT_PAD_L1);
    f = poll();
    CHECK(f.fire[0] && !f.fire[1], "L1 did not fire blue");
    CHECK(!poll().fire[0], "one L1 press fired twice");
    s_p.rt = 255;
    f      = poll();
    CHECK(f.fire[1] && !poll().fire[1], "a pulled trigger fired orange %s", f.fire[1] ? "more than once" : "not at all");
    s_p.rt = 0;
    press(GL_INPUT_PAD_X);
    CHECK(poll().use, "X did not pick up");
    press(GL_INPUT_PAD_SELECT);
    CHECK(poll().restart, "Select did not restart");

    s_p.buttons = GL_INPUT_PAD_A;
    CHECK(poll().jump, "A held did not jump");
    input_resync();
    CHECK(!poll().jump, "A held over a resync jumped");
    s_p.buttons = 0;
    poll();
    s_p.buttons = GL_INPUT_PAD_A;
    CHECK(poll().jump, "A pressed again did not jump");
    s_p.buttons = 0;

    s_p.connected = false;
    s_p.rx        = 127;
    press(GL_INPUT_PAD_R1);
    f = poll();
    CHECK(!f.fire[1] && f.dyaw == 0.0f, "an unplugged pad turned or fired");
    s_p = (gl_input_gamepad_t){0};
    input_resync();
}

// Start is Esc everywhere; the d-pad, A and B are keys only in a menu.
static void test_pad_events(void) {
    s_p = (gl_input_gamepad_t){.connected = true};
    input_pad_events(false);
    s_n_ev = 0;
    press(GL_INPUT_PAD_START | GL_INPUT_PAD_UP | GL_INPUT_PAD_A);
    input_pad_events(false);
    CHECK(s_n_ev == 2 && s_ev[0].args_navigation.key == BSP_INPUT_NAVIGATION_KEY_ESC && s_ev[0].args_navigation.state &&
              !s_ev[1].args_navigation.state,
          "Start in play gave %d events, not Esc down and up", s_n_ev);
    s_n_ev = 0;
    press(GL_INPUT_PAD_UP | GL_INPUT_PAD_A | GL_INPUT_PAD_B);
    input_pad_events(true);
    CHECK(s_n_ev == 6 && s_ev[0].args_navigation.key == BSP_INPUT_NAVIGATION_KEY_UP &&
              s_ev[2].args_navigation.key == BSP_INPUT_NAVIGATION_KEY_RETURN &&
              s_ev[4].args_navigation.key == BSP_INPUT_NAVIGATION_KEY_ESC,
          "the menu keys came out as %d events", s_n_ev);
    s_n_ev = 0;
    input_pad_events(true);
    CHECK(s_n_ev == 0, "nothing pressed gave %d events", s_n_ev);
    s_p = (gl_input_gamepad_t){0};
}

int main(void) {
    input_init();
    test_tap_between_frames();
    test_hold_fires_once();
    test_bindings();
    test_navigation_keys();
    test_resync_clears();
    test_mouse();
    test_gamepad();
    test_pad_events();
    if (s_fail) {
        printf("input tests: %d failed\n", s_fail);
        return 1;
    }
    printf("input tests: all passed\n");
    return 0;
}
