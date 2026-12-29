$ErrorActionPreference = 'Stop'
$logDir = 'D:\项目\项目3；无线图传\logs'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$sevenZip = 'D:\software\7-Zip\7z.exe'
$zip = 'D:\项目\项目3；无线图传\downloads\esp-idf-v6.1.zip'
$outDir = 'D:\software\Espressif-6.1\v6.1'
$args = @('x', $zip, "-o$outDir", '-y', '-bb1')
$p = Start-Process -FilePath $sevenZip -ArgumentList $args -WindowStyle Hidden -RedirectStandardOutput (Join-Path $logDir '7z_extract.log') -RedirectStandardError (Join-Path $logDir '7z_extract_err.log') -PassThru
Write-Output ("SEVENZIP_PID=" + $p.Id)
