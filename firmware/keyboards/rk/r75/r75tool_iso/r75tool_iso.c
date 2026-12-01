// Copyright 2024 SDK (@sdk66), 2026 qcoppi
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Hardware del Royal Kludge R75 ISO (con cable): alimentación de los LED RGB y los dos
// LED de estado (Win Lock y Mac). Basado en el firmware de la comunidad (snakkarike/sdk66).
#include QMK_KEYBOARD_H

#define LED_ENABLE_PIN A5

void keyboard_pre_init_kb(void) {
    // Encender la alimentación de los LED RGB
    gpio_set_pin_output(LED_ENABLE_PIN);
    gpio_write_pin_high(LED_ENABLE_PIN);

    // LED de Win Lock y de Mac: se apagan con nivel ALTO
    gpio_set_pin_output(LED_WIN_LOCK_PIN);
    gpio_write_pin_high(LED_WIN_LOCK_PIN);
    gpio_set_pin_output(LED_MAC_PIN);
    gpio_write_pin_high(LED_MAC_PIN);

    keyboard_pre_init_user();
}

void suspend_power_down_kb(void) {
    gpio_write_pin_low(LED_ENABLE_PIN); // apagar los LED RGB al suspender el PC
    suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
    gpio_write_pin_high(LED_ENABLE_PIN);
    suspend_wakeup_init_user();
}

void housekeeping_task_kb(void) {
    // Win Lock (Fn + Win bloquea la tecla Windows): LED encendido = bloqueada
    gpio_write_pin(LED_WIN_LOCK_PIN, !keymap_config.no_gui);

    // El LED de Mac lo decide el keymap (según la capa activa).
    // El firmware de la comunidad no llamaba a esta función y por eso nunca se ejecutaba.
    housekeeping_task_user();
}
