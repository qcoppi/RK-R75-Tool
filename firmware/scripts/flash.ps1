<#
Flashea un firmware en el R75 (en modo flasheo) y lo verifica leyendo el chip.
Usa wb32-dfu-updater_cli de QMK MSYS. NUNCA usa la opción -t (puede borrar el chip).

  firmware\scripts\flash.ps1 firmware\out\R75Tool-R75-ISO-1.0.0.bin
  firmware\scripts\flash.ps1 "$HOME\Documents\R75Tool-copias\R75-ISO-E483-firmware-fabrica.bin"   # volver al de fábrica

Antes: pon el teclado en modo flasheo con Fn + Shift derecho + Esc.
No desenchufes el teclado mientras se ejecuta.
#>
param([Parameter(Mandatory)] [string]$Image)

$ErrorActionPreference = 'Continue'
$bash = 'C:\QMK_MSYS\usr\bin\bash.exe'
$env:MSYSTEM = 'MINGW64'

function Fail([string]$msg) { Write-Host "ERROR: $msg" -ForegroundColor Red; exit 1 }
function To-Msys([string]$p) { '/' + $p.Substring(0, 1).ToLower() + $p.Substring(2).Replace('\', '/') }
function Invoke-Dfu([string]$args_) {
    # El progreso de la herramienta sale por stderr: lo convertimos en texto normal
    & $bash -lc "wb32-dfu-updater_cli $args_" 2>&1 | ForEach-Object { "$_" } |
        Where-Object { $_ -notmatch 'Welcome to QMK|Documentation:|Support:|run \S*\[|hide_welcome|get started|start building|^\s*$|/etc/hosts|If you have not' }
}

# ---- 1. el archivo
if (-not (Test-Path $Image)) { Fail "No existe $Image" }
$Image = (Resolve-Path $Image).Path
$bytes = [IO.File]::ReadAllBytes($Image)
if ($bytes.Length -lt 4096 -or $bytes.Length -gt 262144) { Fail "Tamaño inesperado ($($bytes.Length) bytes): debe estar entre 4 KB y 256 KB." }
$sp = [BitConverter]::ToUInt32($bytes, 0); $reset = [BitConverter]::ToUInt32($bytes, 4)
if (($sp -band 0xFFF00000) -ne 0x20000000 -or ($reset -band 0xFFF00000) -ne 0x08000000) {
    Fail ("No parece un firmware para este chip (pila 0x{0:X8}, arranque 0x{1:X8})." -f $sp, $reset)
}
Write-Host ("Firmware: {0} ({1:N0} bytes) · SHA256 {2}" -f (Split-Path $Image -Leaf), $bytes.Length, (Get-FileHash $Image).Hash.ToLower())

# ---- 2. el teclado en modo flasheo (y solo uno)
$devices = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object InstanceId -match 'VID_342D&PID_DFA0')
if ($devices.Count -eq 0) { Fail 'El teclado no está en modo flasheo (Fn + Shift derecho + Esc).' }
if ($devices.Count -gt 1) { Fail 'Hay más de un dispositivo WestBerry en modo flasheo: deja solo el R75.' }
if ($devices[0].Status -ne 'OK') { Fail "Windows no tiene driver para el modo flasheo (estado: $($devices[0].Status))." }

# ---- 3. escribir
Write-Host "`nEscribiendo... NO desenchufes el teclado." -ForegroundColor Yellow
Invoke-Dfu "-s 0x08000000 -D '$(To-Msys $Image)'"

# ---- 4. leer y comparar
$check = Join-Path $env:TEMP ("r75-verificacion-{0:yyyyMMdd-HHmmss}.bin" -f (Get-Date))
Write-Host "`nLeyendo el chip para comprobar..."
Invoke-Dfu "-s 0x08000000 -Z 262144 -U '$(To-Msys $check)'" | Out-Null
if (-not (Test-Path $check)) { Fail 'No se ha podido leer el chip para comprobarlo. NO desenchufes y avisa.' }
$read = [IO.File]::ReadAllBytes($check)
$diff = -1
for ($i = 0; $i -lt $bytes.Length; $i++) { if ($read[$i] -ne $bytes[$i]) { $diff = $i; break } }
if ($diff -ge 0) { Fail ("El chip NO coincide con el archivo (primera diferencia en 0x{0:X5}). NO desenchufes y avisa." -f $diff) }
Write-Host ("`nOK: los {0:N0} bytes del chip coinciden con el archivo." -f $bytes.Length) -ForegroundColor Green
Write-Host 'Ahora desenchufa el teclado, espera 3 segundos y vuelve a enchufarlo.'
