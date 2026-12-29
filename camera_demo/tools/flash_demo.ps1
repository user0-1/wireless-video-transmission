param(
    [Parameter(Mandatory = $true)]
    [string]$Port,
    [int]$Baud = 460800
)

$ErrorActionPreference = 'Stop'
foreach ($name in @('MSYSTEM','MSYSTEM_CWD','MSYSTEM_CHOST','PLINK_PROTOCOL','TERM','OSTYPE','SHELL','SHLVL','_','PWD','OLDPWD')) {
    Remove-Item -Path "Env:$name" -ErrorAction SilentlyContinue
}
$env:PYTHONUTF8 = '1'
. 'C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1'

$projectRoot = Split-Path -Parent $PSScriptRoot
$proof = Join-Path $projectRoot 'build-proof-esp32s3'
$bootloader = Join-Path $proof 'bootloader.bin'
$partitions = Join-Path $proof 'partition-table.bin'
$application = Join-Path $proof 'camera_udp_demo.bin'
foreach ($file in @($bootloader, $partitions, $application)) {
    if (-not (Test-Path $file)) { throw "Firmware artifact missing: $file}" }
}

& python -m esptool --chip esp32s3 -p $Port -b $Baud `
    --before default-reset --after hard-reset write-flash `
    --flash-mode dio --flash-size 16MB --flash-freq 80m `
    0x0 $bootloader 0x8000 $partitions 0x10000 $application
exit $LASTEXITCODE
