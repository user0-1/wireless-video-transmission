$ErrorActionPreference = 'Stop'
$logDir = 'D:\项目\项目3；无线图传\logs'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$cmd = 'call C:\Espressif\tools\Microsoft.v6.1_profile.bat >nul 2>&1 && set PIP_INDEX_URL=https://pypi.tuna.tsinghua.edu.cn/simple && python "%IDF_PATH%\tools\idf_tools.py" --non-interactive install-python-env'
$p = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', $cmd -WindowStyle Hidden -RedirectStandardOutput (Join-Path $logDir 'pyenv_sync.log') -RedirectStandardError (Join-Path $logDir 'pyenv_sync_err.log') -PassThru
Write-Output ("SYNC_PID=" + $p.Id)
