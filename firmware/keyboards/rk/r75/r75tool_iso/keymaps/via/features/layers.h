// Capas del R75 ISO: las mismas que el firmware de fábrica, en el mismo orden.
#pragma once

enum layers {
    L_WIN = 0,  // Base (Windows)
    L_WIN_FN,   // Fn en modo Windows
    L_MAC,      // Base en modo Mac (Alt y Win cambiados). Fn + S para entrar, Fn + A para salir
    L_MAC_FN,   // Fn en modo Mac
    L_EXTRA,    // Fn + Shift derecho (o Fn + O / Fn + L): modo flasheo y SOCD
};
