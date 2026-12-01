# Compila el firmware desde PowerShell usando QMK MSYS (https://msys.qmk.fm).
# No flashea nada: el resultado queda en firmware\out\.
$ErrorActionPreference = 'Stop'

$msys = if ($env:QMK_MSYS) { $env:QMK_MSYS } else { 'C:\QMK_MSYS' }
$bash = Join-Path $msys 'usr\bin\bash.exe'
if (-not (Test-Path $bash)) {
    throw "No encuentro QMK MSYS en $msys. Instálalo desde https://msys.qmk.fm"
}

# Ruta del script build.sh en formato de MSYS (/c/Users/...)
$script = (Resolve-Path (Join-Path $PSScriptRoot 'build.sh')).Path
$script = '/' + $script.Substring(0, 1).ToLower() + $script.Substring(2).Replace('\', '/')

$env:MSYSTEM = 'MINGW64'   # el entorno de QMK MSYS
$env:CHERE_INVOKING = '1'  # no cambiar de carpeta al abrir bash

# git y qmk escriben su progreso por la salida de errores. Con 'Stop', PowerShell 5.1 lo
# tomaría como un fallo y cortaría a la mitad: aquí solo cuenta el código de salida real.
$ErrorActionPreference = 'Continue'
& $bash -lc "bash '$script'" 2>&1 | ForEach-Object { "$_" }
if ($LASTEXITCODE -ne 0) { throw "La compilación ha fallado (código $LASTEXITCODE)" }
