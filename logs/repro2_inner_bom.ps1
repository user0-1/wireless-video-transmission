$ErrorActionPreference = 'Continue'
foreach ($v in @('MSYSTEM','MSYSTEM_CWD','MSYSTEM_CHOST','PLINK_PROTOCOL','TERM','OSTYPE','SHELL','SHLVL','_','PWD','OLDPWD')) { Remove-Item -Path "Env:$v" -ErrorAction SilentlyContinue }
$env:PYTHONUTF8 = '1'
. 'C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1' | Out-Null
Set-Location 'D:\项目\项目3；无线图传\hello_world'
& python -c "import subprocess; r=subprocess.run(['C:/Espressif/tools/cmake/4.0.3/bin/cmake.exe','--version'],capture_output=True,text=True); print('RC=',r.returncode); print('OUT=',r.stdout[:60]); print('ERR=',r.stderr[:80])"
Write-Output ('PYSPAWN_EXIT=' + $LASTEXITCODE)
