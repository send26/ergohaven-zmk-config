/*
 * Russian letter as the US scancode of its JCUKEN position.
 *
 * Mac Russian and Windows both map that scancode, so E+R (Alt+Shift inside
 * Horizon) changes the letters with the layout indicator. CP1251 Alt codes
 * did not: Windows decodes Alt+0nnn with the active layout, and an English
 * layout printed âàûâàô for ваываф.
 *
 * ё is the exception. Mac Russian puts it on backslash. Russian – PC puts
 * it on grave, so Horizon sends grave. Option is already masked by ie_opt.
 */

#define DT_DRV_COMPAT zmk_behavior_ru_horizon

#include <drivers/behavior.h>
#include <dt-bindings/zmk/hid_usage.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>

#include "horizon_mode.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define RU_HELD_MAX 256

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static uint32_t ru_held[RU_HELD_MAX];

static int key_event(uint32_t code, bool pressed, int64_t timestamp) {
    int rc = raise_zmk_keycode_state_changed_from_encoded(code, pressed, timestamp);

    if (rc == 0 || pressed) {
        return rc;
    }
    rc = raise_zmk_keycode_state_changed_from_encoded(code, false, timestamp);
    if (rc != 0) {
        LOG_WRN("ru: key release failed: %d", rc);
    }
    return rc;
}

/* Mac binding for ё is backslash. Windows Russian – PC types ё from grave. */
static uint32_t output_scancode(uint32_t encoded) {
    if (zmk_horizon_active() && ZMK_HID_USAGE_PAGE(encoded) == HID_USAGE_KEY &&
        ZMK_HID_USAGE_ID(encoded) == HID_USAGE_KEY_KEYBOARD_BACKSLASH_AND_PIPE) {
        return ZMK_HID_USAGE(HID_USAGE_KEY, HID_USAGE_KEY_KEYBOARD_GRAVE_ACCENT_AND_TILDE);
    }
    return encoded;
}

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                     struct zmk_behavior_binding_event event) {
    uint32_t code;
    int rc;

    if (event.position >= RU_HELD_MAX) {
        return -EINVAL;
    }
    code = output_scancode(binding->param1);
    rc = key_event(code, true, event.timestamp);
    if (rc != 0) {
        return rc;
    }
    ru_held[event.position] = code;
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_keymap_binding_released(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    if (event.position >= RU_HELD_MAX || ru_held[event.position] == 0U) {
        return ZMK_BEHAVIOR_OPAQUE;
    }
    if (key_event(ru_held[event.position], false, event.timestamp) != 0) {
        ru_held[event.position] = 0;
        return -EIO;
    }
    ru_held[event.position] = 0;
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_ru_horizon_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
};

#define RU_HORIZON_INST(n)                                                                         \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_ru_horizon_driver_api);

DT_INST_FOREACH_STATUS_OKAY(RU_HORIZON_INST)

#endif
