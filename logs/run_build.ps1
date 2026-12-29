$ErrorActionPreference = 'Stop'
$logDir = 'D:\项目\项目3；无线图传\logs'
$p = Start-Process -FilePath 'C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe' -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','D:\项目\项目3；无线图传\logs\build_hello_world_bom.ps1' -WindowStyle Hidden -RedirectStandardOutput (Join-Path $logDir 'build_hello_world.log') -RedirectStandardError (Join-Path $logDir 'build_hello_world_err.log') -PassThru
Write-Output ("BUILD_PID=" + $p.Id)
