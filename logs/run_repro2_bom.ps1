$logDir = 'D:\项目\项目3；无线图传\logs'
$p = Start-Process -FilePath 'C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe' -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','D:\项目\项目3；无线图传\logs\repro2_inner_bom.ps1' -WindowStyle Hidden -RedirectStandardOutput (Join-Path $logDir 'repro2_out.log') -RedirectStandardError (Join-Path $logDir 'repro2_err.log') -PassThru
$p.WaitForExit()
