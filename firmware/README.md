# Firmware de R75 Tool para el Royal Kludge R75 ISO

Firmware QMK para el **R75 con cable, versión ISO** (USB `342D:E483`, chip WestBerry WB32FQ95, bootloader `wb32-dfu`). Es el de fábrica más **SOCD (Snap Tap)**, que R75 Tool puede activar y desactivar.

> ⚠️ **Probado en un solo teclado** (R75 ISO español, `342D:E483`): teclas, Fn, rueda, iluminación y SOCD en Valorant. Flashear firmware puede dejar el teclado inservible si algo sale mal (por ejemplo, si se desenchufa a mitad). No lo flashees en otros modelos: ANSI (`E484`), R75 Pro o versiones inalámbricas. Hazlo bajo tu responsabilidad; puede afectar a la garantía.

## Qué cambia respecto al de fábrica

| | |
| --- | --- |
| Capas | Las **mismas 5 capas del firmware de fábrica**, tecla a tecla (Windows, Fn, Mac, Fn Mac y extra) |
| SOCD | Ejes W/S y A/D; modos «gana la última» (Snap Tap), neutral y «gana la primera». **Desactivado al encender** salvo que lo guardes activado |
| Atajos | **Fn + Shift derecho + T**: SOCD sí/no · **+ Y**: cambiar modo · **+ Esc**: modo flasheo (como el de fábrica) |
| App | R75 Tool puede activar/desactivar el SOCD (también automáticamente solo en ciertos juegos), cambiar modo y teclas, NKRO y bloqueo de Win |
| Seguridad | **Fn + Espacio ya no borra la configuración** (en el de fábrica era `QK_CLEAR_EEPROM`) |
| Recuperación | Mantener **Espacio** pulsado al enchufar el cable entra en modo flasheo (bootmagic) |
| Quitado | Las funciones inalámbricas de RK (`0x7E16`…), que en el modelo con cable no hacían nada |

La iluminación usa los mismos efectos y la misma numeración que el de fábrica. Los atajos de iluminación de Fn pasan a los keycodes actuales de QMK (`RM_*`).

## Instalar

Necesitas [QMK MSYS](https://msys.qmk.fm) (con la opción «Install drivers», que instala el driver WinUSB del modo flasheo). Desde PowerShell, en la raíz del repositorio:

1. **Copia de tu configuración**: R75 Tool → Ajustes → Copia de seguridad → Exportar.
2. **Modo flasheo**: pulsa **Fn + Shift derecho + Esc**. El teclado deja de escribir y Windows lo ve como «WB Device in DFU Mode».
3. **Copia del firmware actual** (la vuelta atrás; RK no publica el de fábrica). Solo lee, dos veces, y comprueba que coinciden:
   ```powershell
   firmware\scripts\backup.ps1
   ```
   Guárdala también fuera del PC.
4. **Flashear** (con el teclado aún en modo flasheo). Escribe y después lee el chip para comprobarlo byte a byte. **No desenchufes el teclado mientras tanto**:
   ```powershell
   firmware\scripts\flash.ps1 firmware\out\R75Tool-R75-ISO-1.0.0.bin
   ```
5. Desenchufa, espera 3 segundos y vuelve a enchufar. La iluminación vuelve al color por defecto; tus capas son las de fábrica.

**Volver al firmware de fábrica**: modo flasheo (Fn + Shift derecho + Esc, o mantener **Espacio** al enchufar) y `firmware\scripts\flash.ps1` con tu copia del paso 3.

## Compilar

Necesitas [QMK MSYS](https://msys.qmk.fm) (Windows). Desde PowerShell, en la raíz del repositorio:

```powershell
firmware\scripts\build.ps1
```

La primera vez descarga QMK (la versión exacta `180f394b`) y tarda unos minutos. El resultado queda en `firmware\out\` (`.bin`, `.hex` y `SHA256SUMS.txt`). **El script nunca flashea nada.**

## Canal de control (para desarrolladores)

Comandos «custom value» de VIA en el **canal 0** (raw HID, usage page `0xFF60`, usage `0x61`). Mismo protocolo que [RK Lumen](https://github.com/jamimmehdi/rk-lumen) más una firma propia:

| id | leer | cambiar |
| --- | --- | --- |
| `0x01` | `[versión, bits de funciones]` | – |
| `0x02` | SOCD `[0/1]` | `[0/1]` |
| `0x03` / `0x04` | modo SOCD W/S y A/D | `[modo]` (0 off, 1 última, 2 neutral, 3 tecla 0, 4 tecla 1, 5 primera) |
| `0x05` | NKRO `[0/1]` | `[0/1]` |
| `0x06` | bloqueo de Win `[0/1]` | `[0/1]` |
| `0x07` | `[capa más alta, máscara]` | – |
| `0x08` / `0x09` | teclas `[k0, k1]` de cada eje | `[k0, k1]` |
| `0x52` | firma `"R75T"` | – |
| guardar (`0x09`) | – | guarda SOCD, NKRO y bloqueo de Win |

**Importante:** el firmware de **fábrica** de RK también usa el canal 0 (ids `0x01`–`0x04`, con otro significado). Antes de enviar nada, comprueba la firma `"R75T"` del id `0x52`: RK contesta `0xFF` a ese id.

## Créditos y licencia

GPL-3.0 (ver [LICENSE](LICENSE)). La app R75 Tool, fuera de esta carpeta, es MIT.

- [QMK Firmware](https://github.com/qmk/qmk_firmware) (GPL-2.0-or-later).
- Definición del R75 de la comunidad: @sdk66, @iamdanielv y [snakkarike/Royal-Kludge-R75](https://github.com/snakkarike/Royal-Kludge-R75); versión ISO de [wl21st/Royal-Kludge-R75](https://github.com/wl21st/Royal-Kludge-R75).
- [SOCD Cleaner](https://getreuer.info/posts/keyboards/socd-cleaner) de Pascal Getreuer (Apache-2.0), con el modo «gana la primera» de RK Lumen.
- Canal de control basado en `lumen_link.c` de [RK Lumen](https://github.com/jamimmehdi/rk-lumen).
