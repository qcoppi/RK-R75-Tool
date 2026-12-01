// Indicadores con la iluminación RGB (mínimos: la iluminación normal no se toca).
#pragma once

#include QMK_KEYBOARD_H

// Hace parpadear W A S D: verde si el SOCD se ha activado, rojo si se ha desactivado.
void indicators_blink_socd(bool enabled);
