$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$issPath = Join-Path $scriptDir "AlexoundsVoiceChanger.iss"

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc))
{
    throw "No se encontro ISCC.exe. Instala Inno Setup 6 y vuelve a ejecutar este script."
}

if (-not (Test-Path (Join-Path $scriptDir "..\build-vs2022-icon\VoiceChanger_artefacts\Debug\Standalone\Alexounds Voice Changer.exe")))
{
    throw "No se encontro el ejecutable. Compila primero el target Standalone en build-vs2022-icon."
}

Push-Location $scriptDir
try
{
    & $iscc $issPath
}
finally
{
    Pop-Location
}

Write-Host ""
Write-Host "Instalador generado en: $scriptDir\AlexoundsVoiceChangerInstaller.exe"
