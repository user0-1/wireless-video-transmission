$ErrorActionPreference = 'Continue'
foreach ($v in @('MSYSTEM','MSYSTEM_CWD','MSYSTEM_CHOST','PLINK_PROTOCOL','TERM','OSTYPE','SHELL','SHLVL','_','PWD','OLDPWD')) {
  Remove-Item -Path "Env:$v" -ErrorAction SilentlyContinue
}
$env:PYTHONUTF8 = '1'
. 'C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1' | Out-Null
Write-Output '=== direct cmake ==='
& 'C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe' --version
Write-Output ('CMAKE_DIRECT_EXIT=' + $LASTEXITCODE)
Write-Output '=== cmake after cd to Chinese path ==='
Set-Location 'D:\项目\项目3；无线图传\hello_world'
& 'C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe' --version
Write-Output ('CMAKE_CHINESE_CWD_EXIT=' + $LASTEXITCODE)
Write-Output '=== ninja ==='
& 'C:\Espressif\tools\ninja\1.12.1\ninja.exe' --version
Write-Output ('NINJA_EXIT=' + $LASTEXITCODE)
