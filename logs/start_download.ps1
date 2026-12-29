$ErrorActionPreference = 'Stop'
$dlDir = 'D:\项目\项目3；无线图传\downloads'
New-Item -ItemType Directory -Force -Path $dlDir | Out-Null
$curlArgs = @(
  '-L',
  '--fail',
  '--retry','2',
  '--connect-timeout','30',
  '-o',(Join-Path $dlDir 'esp-idf-v6.1.zip'),
  'https://dl.espressif.cn/github_assets/espressif/esp-idf/releases/download/v6.1/esp-idf-v6.1.zip'
)
$p = Start-Process -FilePath 'C:\Windows\System32\curl.exe' -ArgumentList $curlArgs -WindowStyle Hidden -RedirectStandardOutput (Join-Path $dlDir 'curl_stdout.log') -RedirectStandardError (Join-Path $dlDir 'curl_stderr.log') -PassThru
Write-Output ("CURL_PID=" + $p.Id)
