$ErrorActionPreference = 'Stop'
$env:GIT_TERMINAL_PROMPT = '0'
$logDir = 'D:\项目\项目3；无线图传\logs'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$eimArgs = @(
  'install',
  '--path','D:\software\Espressif-6.1',
  '--idf-versions','v6.1',
  '--target','esp32s3',
  '--non-interactive','true',
  '--install-all-prerequisites','true',
  '--create-bat-activation-script','true',
  '--do-not-track','true',
  '--esp-idf-json-path','D:\software\Espressif-6.1\tools',
  '--idf-mirror','https://jihulab.com/esp-mirror',
  '--mirror','https://dl.espressif.cn/github_assets',
  '--pypi-mirror','https://pypi.tuna.tsinghua.edu.cn/simple',
  '--log-file',(Join-Path $logDir 'eim_install3.log'),
  '-v'
)
$p = Start-Process -FilePath 'C:\Program Files\eim\eim.exe' -ArgumentList $eimArgs -WindowStyle Hidden -RedirectStandardOutput (Join-Path $logDir 'eim_stdout3.log') -RedirectStandardError (Join-Path $logDir 'eim_stderr3.log') -PassThru
Write-Output ("EIM_PID=" + $p.Id)
