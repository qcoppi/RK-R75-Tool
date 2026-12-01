// Canal de control para la app (R75 Tool). Mismo protocolo que RK Lumen (jamimmehdi/rk-lumen).
//
// Usa los comandos "custom value" de VIA en el canal 0 (los canales 1-5 son de QMK):
//   leer   : [0x08, 0x00, id, ...]  -> la respuesta trae el valor desde data[3]
//   cambiar: [0x07, 0x00, id, ...]
//   guardar: [0x09, 0x00]            -> guarda SOCD, NKRO y bloqueo de Win en la EEPROM
// OJO: el firmware de fábrica de RK TAMBIÉN usa el canal 0 (ids 0x01-0x04, con otro significado).
// Por eso la app solo habla con este canal si antes lee la firma "R75T" en el id 0x52.
//
// id   | leer                         | cambiar
// 0x01 | [versión, bits de funciones] | -
// 0x02 | SOCD activo [0/1]            | [0/1]
// 0x03 | modo SOCD W/S                | [modo]  (0 off, 1 último gana, 2 neutral,
// 0x04 | modo SOCD A/D                | [modo]   3 gana tecla 0, 4 gana tecla 1, 5 gana la primera)
// 0x05 | NKRO [0/1]                   | [0/1]
// 0x06 | bloqueo tecla Win [0/1]      | [0/1]
// 0x07 | [capa más alta, máscara]     | -
// 0x08 | teclas eje vertical [k0, k1] | [k0, k1] (keycodes básicos)
// 0x09 | teclas eje horizontal        | [k0, k1]
// 0x52 | firma ['R','7','5','T']      | -
#pragma once

#include "quantum.h"

// Carga los ajustes guardados (si no hay nada guardado, el SOCD queda desactivado).
void app_link_load(void);

// Olvida qué teclas estaban "ignoradas" por el SOCD (al activarlo, desactivarlo o cambiar el modo).
void app_link_clear_socd_state(void);
