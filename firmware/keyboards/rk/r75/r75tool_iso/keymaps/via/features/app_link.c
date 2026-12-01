// Canal de control para la app. Protocolo en app_link.h.
// Basado en lumen_link.c de RK Lumen (jamimmehdi/rk-lumen, GPL).
#include "app_link.h"
#include "via.h"
#include "eeconfig.h"
#include "socd_cleaner.h"
#include "indicators.h"

extern socd_cleaner_t socd_v;
extern socd_cleaner_t socd_h;

#define APP_MAGIC 0xA5      // marca de "hay ajustes guardados"
#define APP_FW_VERSION 1

enum app_value_id {
    AV_INFO        = 0x01,
    AV_SOCD_ON     = 0x02,
    AV_SOCD_MODE_V = 0x03,
    AV_SOCD_MODE_H = 0x04,
    AV_NKRO        = 0x05,
    AV_GUI_LOCK    = 0x06,
    AV_LAYER       = 0x07,
    AV_SOCD_KEYS_V = 0x08,
    AV_SOCD_KEYS_H = 0x09,
    // Firma: "R75T". El firmware de fábrica de RK también usa el canal 0 (ids 0x01-0x04),
    // así que la app solo se fía de que este es nuestro firmware si lee esta firma exacta.
    AV_SIGNATURE   = 0x52,
};

enum app_caps {
    AC_SOCD      = 1 << 0,
    AC_NKRO      = 1 << 1,
    AC_GUI_LOCK  = 1 << 2,
    AC_LAYER     = 1 << 3,
    AC_SOCD_KEYS = 1 << 4,
};

// Lo que se guarda en la EEPROM (8 bytes = VIA_EEPROM_CUSTOM_CONFIG_SIZE)
typedef struct __attribute__((packed)) {
    uint8_t magic;
    uint8_t enabled;
    uint8_t mode_v;
    uint8_t mode_h;
    uint8_t keys_v[2];
    uint8_t keys_h[2];
} app_cfg_t;

_Static_assert(sizeof(app_cfg_t) <= VIA_EEPROM_CUSTOM_CONFIG_SIZE, "app_cfg_t no cabe en la EEPROM reservada");

void app_link_clear_socd_state(void) {
    socd_v.ignored[0] = socd_v.ignored[1] = false;
    socd_h.ignored[0] = socd_h.ignored[1] = false;
}

static bool valid_mode(uint8_t m) {
    return m < SOCD_CLEANER_NUM_RESOLUTIONS;
}

static bool valid_key(uint8_t k) {
    return k >= KC_A && k <= KC_RGUI; // solo teclas básicas y modificadores
}

static bool valid_pair(uint8_t k0, uint8_t k1) {
    return valid_key(k0) && valid_key(k1) && k0 != k1;
}

void app_link_load(void) {
    app_cfg_t cfg;
    via_read_custom_config(&cfg, 0, sizeof(cfg));
    if (cfg.magic != APP_MAGIC) return; // nada guardado: valores por defecto (SOCD desactivado)
    socd_cleaner_enabled = cfg.enabled ? true : false;
    if (valid_mode(cfg.mode_v)) socd_v.resolution = cfg.mode_v;
    if (valid_mode(cfg.mode_h)) socd_h.resolution = cfg.mode_h;
    if (valid_pair(cfg.keys_v[0], cfg.keys_v[1])) {
        socd_v.keys[0] = cfg.keys_v[0];
        socd_v.keys[1] = cfg.keys_v[1];
    }
    if (valid_pair(cfg.keys_h[0], cfg.keys_h[1])) {
        socd_h.keys[0] = cfg.keys_h[0];
        socd_h.keys[1] = cfg.keys_h[1];
    }
}

static void app_get(uint8_t *command_id, uint8_t *v) {
    switch (v[0]) {
        case AV_INFO:
            v[1] = APP_FW_VERSION;
            v[2] = AC_SOCD | AC_NKRO | AC_GUI_LOCK | AC_LAYER | AC_SOCD_KEYS;
            break;
        case AV_SOCD_ON:     v[1] = socd_cleaner_enabled ? 1 : 0; break;
        case AV_SOCD_MODE_V: v[1] = socd_v.resolution; break;
        case AV_SOCD_MODE_H: v[1] = socd_h.resolution; break;
        case AV_NKRO:        v[1] = keymap_config.nkro ? 1 : 0; break;
        case AV_GUI_LOCK:    v[1] = keymap_config.no_gui ? 1 : 0; break;
        case AV_LAYER:
            v[1] = get_highest_layer(layer_state | default_layer_state);
            v[2] = (uint8_t)(layer_state & 0xFF);
            break;
        case AV_SOCD_KEYS_V: v[1] = socd_v.keys[0]; v[2] = socd_v.keys[1]; break;
        case AV_SOCD_KEYS_H: v[1] = socd_h.keys[0]; v[2] = socd_h.keys[1]; break;
        case AV_SIGNATURE:   v[1] = 'R'; v[2] = '7'; v[3] = '5'; v[4] = 'T'; break;
        default: *command_id = id_unhandled; break;
    }
}

static void app_set(uint8_t *command_id, uint8_t *v) {
    switch (v[0]) {
        case AV_SOCD_ON:
            socd_cleaner_enabled = v[1] ? true : false;
            app_link_clear_socd_state();
            indicators_blink_socd(socd_cleaner_enabled); // aviso en WASD
            break;
        case AV_SOCD_MODE_V:
            if (valid_mode(v[1])) { socd_v.resolution = v[1]; app_link_clear_socd_state(); }
            break;
        case AV_SOCD_MODE_H:
            if (valid_mode(v[1])) { socd_h.resolution = v[1]; app_link_clear_socd_state(); }
            break;
        case AV_NKRO:
            clear_keyboard(); // evita teclas "pegadas" al cambiar el formato del informe USB
            keymap_config.nkro = v[1] ? true : false;
            break;
        case AV_GUI_LOCK:
            keymap_config.no_gui = v[1] ? true : false;
            break;
        case AV_SOCD_KEYS_V:
            if (valid_pair(v[1], v[2])) {
                socd_v.keys[0] = v[1]; socd_v.keys[1] = v[2];
                socd_v.held[0] = socd_v.held[1] = false;
                app_link_clear_socd_state();
            }
            break;
        case AV_SOCD_KEYS_H:
            if (valid_pair(v[1], v[2])) {
                socd_h.keys[0] = v[1]; socd_h.keys[1] = v[2];
                socd_h.held[0] = socd_h.held[1] = false;
                app_link_clear_socd_state();
            }
            break;
        default: *command_id = id_unhandled; break;
    }
}

static void app_save(void) {
    app_cfg_t cfg = {
        .magic   = APP_MAGIC,
        .enabled = socd_cleaner_enabled ? 1 : 0,
        .mode_v  = socd_v.resolution,
        .mode_h  = socd_h.resolution,
        .keys_v  = {socd_v.keys[0], socd_v.keys[1]},
        .keys_h  = {socd_h.keys[0], socd_h.keys[1]},
    };
    via_update_custom_config(&cfg, 0, sizeof(cfg));
    eeconfig_update_keymap(&keymap_config); // NKRO y bloqueo de Win se guardan aquí
}

// El canal 0 es nuestro; QMK atiende los canales de iluminación (1-5) antes de llegar aquí.
void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
    uint8_t *command_id = &data[0];
    if (data[1] != id_custom_channel) {
        *command_id = id_unhandled;
        return;
    }
    switch (*command_id) {
        case id_custom_get_value: app_get(command_id, &data[2]); break;
        case id_custom_set_value: app_set(command_id, &data[2]); break;
        case id_custom_save:      app_save(); break;
        default:                  *command_id = id_unhandled; break;
    }
}
