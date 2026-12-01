// Copyright 2024 SDK (@sdk66), 2026 qcoppi
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Keymap del R75 ISO para R75 Tool.
// Las 5 capas copian las del firmware de fábrica de RK (leídas del teclado con VIA), con estos cambios:
//   - Fn + Espacio ya NO borra la configuración (era QK_CLEAR_EEPROM): ahora no hace nada.
//   - Las funciones propias de RK (0x7E16..0x7E1D, de los modelos inalámbricos) no hacen nada.
//   - Los atajos de iluminación usan los keycodes actuales de RGB Matrix (RM_*).
//   - Capa extra (Fn + Shift derecho): T = SOCD sí/no, Y = modo SOCD (además de Esc = modo flasheo).
#include QMK_KEYBOARD_H

#include "features/layers.h"
#include "features/socd_cleaner.h"
#include "features/app_link.h"
#include "features/indicators.h"

// ------------------------------------------------------------------ SOCD
// Ejes W/S y A/D, "último gana" (Snap Tap). Desactivado al encender salvo que la app lo guarde.
socd_cleaner_t socd_v = {{KC_W, KC_S}, SOCD_CLEANER_LAST};
socd_cleaner_t socd_h = {{KC_A, KC_D}, SOCD_CLEANER_LAST};

enum custom_keycodes {
    SOCD_TOG = SAFE_RANGE, // activar / desactivar el SOCD
    SOCD_MODE,             // último gana -> neutral -> gana la primera
};

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [L_WIN] = LAYOUT(
        KC_ESC,   KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,   KC_F12,   KC_DEL,   KC_MUTE,
        KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,  KC_EQL,   KC_BSPC,  KC_HOME,
        KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,  KC_RBRC,  KC_ENT,   KC_PGUP,
        KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,            KC_BSLS,  KC_PGDN,
        KC_LSFT,  KC_NUBS,  KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,  KC_RSFT,  KC_UP,
        KC_LCTL,  KC_LGUI,  KC_LALT,                      KC_SPC,                                 KC_RALT,  MO(L_WIN_FN),       KC_LEFT,  KC_DOWN,  KC_RGHT
    ),

    [L_WIN_FN] = LAYOUT(
        _______,  KC_MYCM,  KC_WHOM,  KC_MAIL,  KC_CALC,  KC_MSEL,  KC_MSTP,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,  KC_VOLU,  KC_SCRL,  _______,
        _______,  KC_NO,    KC_NO,    KC_NO,    _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  KC_NO,    KC_PSCR,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  MO(L_EXTRA), _______, _______, KC_INS,  _______,  KC_PAUS,
        _______,  KC_NO,    TO(L_MAC), _______, _______,  _______,  _______,  _______,  _______,  MO(L_EXTRA), _______, _______,          RM_NEXT,  KC_END,
        _______,  _______,  KC_NO,    _______,  _______,  _______,  NK_TOGG,  _______,  _______,  RM_HUEU,  _______,  _______,  MO(L_EXTRA), RM_VALU,
        _______,  GU_TOGG,  _______,                      KC_NO,                                  KC_RALT,  _______,            RM_SPDD,  RM_VALD,  RM_SPDU
    ),

    [L_MAC] = LAYOUT(
        KC_ESC,   KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,   KC_F12,   KC_DEL,   KC_MUTE,
        KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,  KC_EQL,   KC_BSPC,  KC_HOME,
        KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,  KC_RBRC,  KC_ENT,   KC_PGUP,
        KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,            KC_BSLS,  KC_PGDN,
        KC_LSFT,  KC_NUBS,  KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,  KC_RSFT,  KC_UP,
        KC_LCTL,  KC_LALT,  KC_LGUI,                      KC_SPC,                                 KC_RALT,  MO(L_MAC_FN),       KC_LEFT,  KC_DOWN,  KC_RGHT
    ),

    [L_MAC_FN] = LAYOUT(
        _______,  KC_BRID,  KC_BRIU,  _______,  _______,  RM_VALD,  RM_VALU,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,  KC_VOLU,  KC_SCRL,  _______,
        _______,  KC_NO,    KC_NO,    KC_NO,    _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  KC_NO,    KC_PSCR,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  MO(L_EXTRA), _______, _______, KC_INS,  _______,  KC_PAUS,
        _______,  TO(L_WIN), KC_NO,   _______,  _______,  _______,  _______,  _______,  _______,  MO(L_EXTRA), _______, _______,          RM_NEXT,  KC_END,
        _______,  _______,  KC_NO,    _______,  _______,  _______,  NK_TOGG,  _______,  _______,  RM_HUEU,  _______,  _______,  MO(L_EXTRA), RM_VALU,
        _______,  _______,  _______,                      KC_NO,                                  KC_RALT,  _______,            RM_SPDD,  RM_VALD,  RM_SPDU
    ),

    [L_EXTRA] = LAYOUT(
        QK_BOOT,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,
        _______,  _______,  _______,  _______,  _______,  SOCD_TOG, SOCD_MODE, _______, _______,  KC_NO,    _______,  _______,  _______,  _______,  _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  KC_NO,    _______,  _______,            _______,  _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,
        _______,  _______,  _______,                      _______,                                _______,  _______,            _______,  _______,  _______
    ),
};

#ifdef ENCODER_MAP_ENABLE
// Igual que el firmware de fábrica: VIA "clockwise = 0" es Vol+ (girar a la derecha).
// Con los pines del encoder en el orden de fábrica (B6, B7), girar a la derecha cuenta como "ccw".
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [L_WIN]    = {ENCODER_CCW_CW(KC_VOLU, KC_VOLD)},
    [L_WIN_FN] = {ENCODER_CCW_CW(KC_VOLU, KC_VOLD)},
    [L_MAC]    = {ENCODER_CCW_CW(KC_VOLU, KC_VOLD)},
    [L_MAC_FN] = {ENCODER_CCW_CW(KC_VOLU, KC_VOLD)},
    [L_EXTRA]  = {ENCODER_CCW_CW(KC_VOLU, KC_VOLD)},
};
#endif
// clang-format on

// ------------------------------------------------------------------ arranque y LED

void keyboard_post_init_user(void) {
    app_link_load(); // ajustes del SOCD guardados por la app (si no hay, desactivado)
}

void housekeeping_task_user(void) {
    // LED "Mac" encendido en modo Mac, como el firmware de fábrica (nivel bajo = encendido)
    bool mac = IS_LAYER_ON(L_MAC) || IS_LAYER_ON(L_MAC_FN);
    gpio_write_pin(LED_MAC_PIN, !mac);
}

// ------------------------------------------------------------------ teclas

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (!process_socd_cleaner(keycode, record, &socd_v)) return false;
    if (!process_socd_cleaner(keycode, record, &socd_h)) return false;

    switch (keycode) {
        case SOCD_TOG:
            if (record->event.pressed) {
                socd_cleaner_enabled = !socd_cleaner_enabled;
                app_link_clear_socd_state();
                indicators_blink_socd(socd_cleaner_enabled);
            }
            return false;

        case SOCD_MODE:
            // Último gana -> neutral -> gana la primera -> último gana...
            if (record->event.pressed) {
                uint8_t next;
                switch (socd_v.resolution) {
                    case SOCD_CLEANER_LAST:    next = SOCD_CLEANER_NEUTRAL; break;
                    case SOCD_CLEANER_NEUTRAL: next = SOCD_CLEANER_FIRST;   break;
                    default:                   next = SOCD_CLEANER_LAST;    break;
                }
                socd_v.resolution = socd_h.resolution = next;
                app_link_clear_socd_state();
            }
            return false;
    }
    return true;
}
