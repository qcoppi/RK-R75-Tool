<#
Copia de seguridad del firmware que tiene ahora el R75 (por ejemplo, el de fábrica, que RK no publica).
SOLO LEE: lee la memoria entera dos veces y comprueba que las dos lecturas son idénticas.
Usa wb32-dfu-updater_cli de QMK MSYS. NUNCA usa -t ni -D.

  firmware\scripts\backup.ps1     # guarda en Documentos\R75Tool-copias

Antes: pon el teclado en modo flasheo con Fn + Shift derecho + Esc.
Después: desenchufa y vuelve a enchufar el teclado.
#>
param([string]$Folder = (Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'R75Tool-copias'))

$ErrorActionPreference = 'Continue'
$bash = 'C:\QMK_MSYS\usr\bin\bash.exe'
$env:MSYSTEM = 'MINGW64'

function Fail([string]$msg) { Write-Host "ERROR: $msg" -ForegroundColor Red; exit 1 }
function To-Msys([string]$p) { '/' + $p.Substring(0, 1).ToLower() + $p.Substring(2).Replace('\', '/') }

$devices = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object InstanceId -match 'VID_342D&PID_DFA0')
if ($devices.Count -eq 0) { Fail 'El teclado no está en modo flasheo (Fn + Shift derecho + Esc).' }
if ($devices.Count -gt 1) { Fail 'Hay más de un dispositivo WestBerry en modo flasheo: deja solo el R75.' }
if ($devices[0].Status -ne 'OK') { Fail "Windows no tiene driver para el modo flasheo (estado: $($devices[0].Status))." }

New-Item -ItemType Directory -Force $Folder | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$reads = foreach ($n in 1, 2) {
    $f = Join-Path $Folder "R75-firmware-$stamp-lectura$n.bin"
    & $bash -lc "wb32-dfu-updater_cli -s 0x08000000 -Z 262144 -U '$(To-Msys $f)'" 2>&1 | Out-Null
    if (-not (Test-Path $f) -or (Get-Item $f).Length -ne 262144) { Fail "La lectura $n no se ha completado." }
    $f
}

$h1 = (Get-FileHash $reads[0]).Hash; $h2 = (Get-FileHash $reads[1]).Hash
if ($h1 -ne $h2) { Fail 'Las dos lecturas NO coinciden: repite la copia.' }

$bytes = [IO.File]::ReadAllBytes($reads[0])
$sp = [BitConverter]::ToUInt32($bytes, 0); $reset = [BitConverter]::ToUInt32($bytes, 4)
if (($sp -band 0xFFF00000) -ne 0x20000000 -or ($reset -band 0xFFF00000) -ne 0x08000000) {
    Fail 'La copia no parece un firmware (¿chip protegido?). No flashees nada.'
}

$final = Join-Path $Folder "R75-firmware-$stamp.bin"
Move-Item $reads[0] $final; Remove-Item $reads[1]
Write-Host "`nOK: copia verificada (dos lecturas idénticas)." -ForegroundColor Green
Write-Host "$final"
Write-Host "SHA256 $($h1.ToLower())"
Write-Host 'Guárdala también fuera de este PC. Ahora desenchufa y vuelve a enchufar el teclado.'
