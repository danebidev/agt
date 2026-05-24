#include <agt/input/input.hpp>

#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <xkbcommon/xkbcommon-x11.h>
#include <X11/extensions/XKB.h>
#include <dwhbll/console/debug.hpp>

using namespace dwhbll::debug;

namespace agt::input {

Keyboard::Keyboard() {
    ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);

    compose_table = xkb_compose_table_new_from_locale(ctx, "en_US.UTF-8",
                                                      XKB_COMPOSE_COMPILE_NO_FLAGS);

    compose_state = xkb_compose_state_new(compose_table, XKB_COMPOSE_STATE_NO_FLAGS);
}

Keyboard::~Keyboard() {
    if (compose_state) xkb_compose_state_unref(compose_state);
    if (compose_table) xkb_compose_table_unref(compose_table);
    if (state) xkb_state_unref(state);
    if (keymap) xkb_keymap_unref(keymap);
    if (ctx) xkb_context_unref(ctx);
}

void Keyboard::feedKey(uint32_t keycode, bool pressed, Input& input) {
    if (!state) return;

    xkb_state_update_key(state, keycode, pressed ? XKB_KEY_DOWN : XKB_KEY_UP);
    update_modifiers();

    xkb_keysym_t sym = xkb_state_key_get_one_sym(state, keycode);

    uint32_t evdev_keycode = keycode - 8;

    if(pressed)
        input.key_down({ evdev_keycode, sym, modifiers });
    else
        input.key_up({ evdev_keycode, sym, modifiers });

    if (pressed) {
        xkb_compose_state_feed(compose_state, sym);

        if (xkb_compose_state_get_status(compose_state) == XKB_COMPOSE_COMPOSED) {
            char buf[64];
            int n = xkb_compose_state_get_utf8(compose_state, buf, sizeof(buf));

            if (n > 0)
                input.text(std::string(buf, n));

            xkb_compose_state_reset(compose_state);
            return;
        }

        char buf[64];
        int n = xkb_state_key_get_utf8(state, keycode, buf, sizeof(buf));

        if (n > 0 && static_cast<unsigned char>(buf[0]) >= 32)
            input.text(std::string(buf, n));
    }
}

void Keyboard::setKeymapFromString(const std::string& str) {
    if (keymap)
        xkb_keymap_unref(keymap);

    keymap = xkb_keymap_new_from_string(
        ctx, str.c_str(),
        XKB_KEYMAP_FORMAT_TEXT_V1,
        XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (!keymap)
        panic("xkb: failed to create keymap");

    if (state)
        xkb_state_unref(state);
    state = xkb_state_new(keymap);
    if (!state)
        panic("xkb: failed to create keymap");
}

void Keyboard::setKeymapFromX11(xcb_connection_t* conn) {
    int core_id = xkb_x11_get_core_keyboard_device_id(conn);

    if (keymap)
        xkb_keymap_unref(keymap);
    keymap = xkb_x11_keymap_new_from_device(ctx, conn, core_id,
                                            XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (!keymap)
        panic("xkb: failed to create keymap");

    if (state)
        xkb_state_unref(state);
    state = xkb_x11_state_new_from_device(keymap, conn, core_id);
    if (!state)
        panic("xkb: failed to create keymap");
}

void Keyboard::updateState(void* xkb_event) {
    if (!state) return;

    XkbAnyEvent* ev = static_cast<XkbAnyEvent*>(xkb_event);

    switch (ev->xkb_type) {
        case XkbStateNotify: {
            XkbStateNotifyEvent* sev = reinterpret_cast<XkbStateNotifyEvent*>(xkb_event);
            xkb_state_update_mask(state, sev->base_mods, sev->latched_mods, sev->locked_mods,
                                   sev->base_group, sev->latched_group, sev->locked_group);
            update_modifiers();
            break;
        }
        case XkbNewKeyboardNotify:
        case XkbMapNotify:
            // TODO: Update keymap
            break;
    }
}

void Keyboard::update_modifiers() {
    modifiers = 0;

    if (xkb_state_mod_name_is_active(state, XKB_MOD_NAME_SHIFT, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Modifiers::SHIFT;

    if (xkb_state_mod_name_is_active(state, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Modifiers::CTRL;

    if (xkb_state_mod_name_is_active(state, XKB_MOD_NAME_ALT, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Modifiers::ALT;

    if (xkb_state_mod_name_is_active(state, XKB_MOD_NAME_LOGO, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Modifiers::SUPER;
}

}
