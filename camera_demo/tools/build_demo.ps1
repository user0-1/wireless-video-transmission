$ErrorActionPreference = 'Stop'

# ESP-IDF 6.1 does not build from MSYS shells or non-ASCII project paths.
foreach ($name in @('MSYSTEM','MSYSTEM_CWD','MSYSTEM_CHOST','PLINK_PROTOCOL','TERM','OSTYPE','SHELL','SHLVL','_','PWD','OLDPWD')) {
    Remove-Item -Path "Env:$name" -ErrorAction SilentlyContinue
}
$env:PYTHONUTF8 = '1'

$projectRoot = Split-Path -Parent $PSScriptRoot
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$stage = "C:\Temp\camera_udp_demo_$stamp"
New-Item -ItemType Directory -Path $stage -Force | Out-Null
Copy-Item -Path (Join-Path $projectRoot 'CMakeLists.txt') -Destination $stage
Copy-Item -Path (Join-Path $projectRoot 'sdkconfig.defaults') -Destination $stage
Copy-Item -Path (Join-Path $projectRoot 'dependencies.lock') -Destination $stage
Copy-Item -Path (Join-Path $projectRoot 'main') -Destination $stage -Recurse

Write-Output "ASCII_BUILD_STAGE=$stage"
. 'C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1'
$idfPy = Join-Path $env:IDF_PATH 'tools\idf.py'
Set-Location $stage

Write-Output '=== idf.py --version ==='
& python $idfPy --version
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Output '=== idf.py set-target esp32s3 ==='
& python $idfPy set-target esp32s3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Output '=== idf.py build ==='
& python $idfPy build
$buildExit = $LASTEXITCODE
Write-Output "BUILD_EXIT=$buildExit"
if ($buildExit -ne 0) { exit $buildExit }

$proofDir = Join-Path $projectRoot 'build-proof-esp32s3'
New-Item -ItemType Directory -Path $proofDir -Force | Out-Null
$artifacts = @(
    'sdkconfig',
    'dependencies.lock',
    'build\camera_udp_demo.bin',
    'build\camera_udp_demo.elf',
    'build\camera_udp_demo.map',
    'build\project_description.json',
    'build\bootloader\bootloader.bin',
    'build\partition_table\partition-table.bin'
)
foreach ($relativePath in $artifacts) {
    $source = Join-Path $stage $relativePath
    if (-not (Test-Path $source)) {
        Write-Error "Expected artifact missing: $source"
        exit 2
    }
    Copy-Item -Path $source -Destination $proofDir -Force
    $item = Get-Item $source
    Write-Output ("ARTIFACT=" + $item.Name + ";BYTES=" + $item.Length)
}
Write-Output "PROOF_DIR=$proofDir"
