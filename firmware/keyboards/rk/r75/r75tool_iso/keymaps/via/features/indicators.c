// Indicadores con la iluminación RGB.
//
// - Iluminación normal siempre (como el firmware de fábrica).
// - Con la capa extra activa (Fn + Shift derecho) se marcan sus teclas especiales.
// - Parpadeos cortos para confirmar cambios (SOCD activado / desactivado).
//
// Números de LED del R75 ISO (salen de "rgb_matrix.layout" en keyboard.json):
//   Esc 21 · Q 48 · W 47 · T 44 · Y 43 · A 51 · S 52 · D 53
#include "indicators.h"
#include "layers.h"
#include "socd_cleaner.h"

#define LED_ESC 21
#define LED_T   44
#define LED_Y   43
#define LED_W   47
#define LED_A   51
#define LED_S   52
#define LED_D   53

extern socd_cleaner_t socd_v;

// ------------------------------------------------------------------ parpadeos

#define BLINK_MAX 8

typedef struct {
    bool     active;
    bool     lit;      // fase actual del parpadeo: encendido / apagado
    uint8_t  led;
    uint8_t  r, g, b;
    uint8_t  toggles;  // cambios de fase que quedan
    uint16_t interval; // ms por fase
    uint32_t last;
} blink_t;

static blink_t blinks[BLINK_MAX];

static void blink(uint8_t led, uint8_t r, uint8_t g, uint8_t b, uint8_t times, uint16_t interval) {
    for (int i = 0; i < BLINK_MAX; i++) {
        if (!blinks[i].active || blinks[i].led == led) {
            blinks[i] = (blink_t){
                .active = true, .lit = true, .led = led, .r = r, .g = g, .b = b,
                .toggles = times * 2, .interval = interval, .last = timer_read32(),
            };
            return;
        }
    }
}

void indicators_blink_socd(bool enabled) {
    const uint8_t leds[] = {LED_W, LED_A, LED_S, LED_D};
    for (int i = 0; i < 4; i++) {
        if (enabled) blink(leds[i], RGB_GREEN, 3, 150);
        else         blink(leds[i], RGB_RED, 3, 150);
    }
}

static void draw_blinks(uint8_t led_min, uint8_t led_max) {
    for (int i = 0; i < BLINK_MAX; i++) {
        blink_t *bl = &blinks[i];
        if (!bl->active) continue;
        if (timer_elapsed32(bl->last) >= bl->interval) {
            bl->last = timer_read32();
            bl->lit  = !bl->lit;
            if (--bl->toggles == 0) { bl->active = false; continue; }
        }
        if (bl->lit) RGB_MATRIX_INDICATOR_SET_COLOR(bl->led, bl->r, bl->g, bl->b);
    }
}

// ------------------------------------------------------------------ capa extra

// Ojo: RGB_MATRIX_INDICATOR_SET_COLOR es una macro de 4 argumentos; RGB_RED y compañía
// cuentan como UNO solo (se expanden después), así que aquí van los valores a mano.
static void draw_extra_layer(uint8_t led_min, uint8_t led_max) {
    RGB_MATRIX_INDICATOR_SET_COLOR(LED_ESC, 0xFF, 0x00, 0x00); // Esc = modo flasheo (rojo)
    if (socd_cleaner_enabled) {
        RGB_MATRIX_INDICATOR_SET_COLOR(LED_T, 0xFF, 0x80, 0x00); // T = SOCD (naranja: activado)
    } else {
        RGB_MATRIX_INDICATOR_SET_COLOR(LED_T, 0x40, 0x40, 0x40); // gris: desactivado
    }
    RGB_MATRIX_INDICATOR_SET_COLOR(LED_Y, 0x00, 0xFF, 0xFF); // Y = cambiar modo SOCD (cian)
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    if (IS_LAYER_ON(L_EXTRA)) draw_extra_layer(led_min, led_max);
    draw_blinks(led_min, led_max);
    return false;
}
