$ErrorActionPreference = 'Continue'
foreach ($v in @('MSYSTEM','MSYSTEM_CWD','MSYSTEM_CHOST','PLINK_PROTOCOL','TERM','OSTYPE','SHELL','SHLVL','_','PWD','OLDPWD')) {
  Remove-Item -Path "Env:$v" -ErrorAction SilentlyContinue
}
$env:PYTHONUTF8 = '1'
. 'C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1'
$idfPy = Join-Path $env:IDF_PATH 'tools\idf.py'
Set-Location 'C:\Temp\hwtest'
Write-Output ('IDF_PATH=' + $env:IDF_PATH)
Write-Output '=== idf.py --version ==='
& python $idfPy --version
Write-Output ('VERSION_EXIT=' + $LASTEXITCODE)
Write-Output '=== idf.py set-target esp32s3 ==='
& python $idfPy set-target esp32s3
Write-Output ('SET_TARGET_EXIT=' + $LASTEXITCODE)
if ($LASTEXITCODE -eq 0) {
  Write-Output '=== idf.py build ==='
  & python $idfPy build
  Write-Output ('BUILD_EXIT=' + $LASTEXITCODE)
}
