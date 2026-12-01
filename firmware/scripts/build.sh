#!/usr/bin/env bash
# Compila el firmware de R75 Tool para el R75 ISO con QMK oficial. NUNCA flashea nada.
# Se ejecuta dentro de QMK MSYS (Windows) o de Linux con el toolchain de QMK instalado.
# Desde PowerShell: firmware\scripts\build.ps1
set -euo pipefail

QMK_COMMIT="180f394b489c238cb231c2bf8b080262155e03c0"   # versión exacta de QMK (la misma que RK Lumen)
KEYBOARD="rk/r75/r75tool_iso"
KEYMAP="via"
VERSION="1.0.0"

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"   # carpeta firmware/
WORK="${QMK_WORK:-$HOME/qmk_r75tool}"

mkdir -p "$WORK"
if [ ! -d "$WORK/qmk_firmware/.git" ]; then
  echo "== Descargando QMK (solo la primera vez, tarda unos minutos)"
  git clone --filter=blob:none https://github.com/qmk/qmk_firmware.git "$WORK/qmk_firmware"
fi
cd "$WORK/qmk_firmware"
git fetch --quiet origin "$QMK_COMMIT" 2>/dev/null || git fetch --quiet origin
git checkout --quiet --force "$QMK_COMMIT"
echo "== Submódulos de QMK (ChibiOS, etc.)"
git submodule update --init --recursive --depth 1

echo "== Copiando el teclado $KEYBOARD"
rm -rf "keyboards/$KEYBOARD"
mkdir -p "keyboards/$(dirname "$KEYBOARD")"
cp -r "$HERE/keyboards/$KEYBOARD" "keyboards/$KEYBOARD"

echo "== Compilando"
export QMK_HOME="$PWD"
qmk compile -kb "$KEYBOARD" -km "$KEYMAP"

NAME="$(echo "$KEYBOARD" | tr '/' '_')_$KEYMAP"
mkdir -p "$HERE/out"
cp ".build/$NAME.bin" "$HERE/out/R75Tool-R75-ISO-$VERSION.bin"
cp ".build/$NAME.hex" "$HERE/out/R75Tool-R75-ISO-$VERSION.hex"
( cd "$HERE/out" && sha256sum "R75Tool-R75-ISO-$VERSION.bin" "R75Tool-R75-ISO-$VERSION.hex" | tee SHA256SUMS.txt )
echo "== Listo: $HERE/out"
