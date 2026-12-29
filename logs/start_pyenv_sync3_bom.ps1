$ErrorActionPreference = 'Stop'
# 清除 MSYS 环境变量，避免 idf_tools.py 误判为 Mingw 环境
foreach ($v in @('MSYSTEM','MSYSTEM_CWD','MSYSTEM_CHOST','PLINK_PROTOCOL','TERM','OSTYPE','SHELL','SHLVL','_','PWD','OLDPWD','HOME')) {
  Remove-Item -Path "Env:$v" -ErrorAction SilentlyContinue
}
$logDir = 'D:\项目\项目3；无线图传\logs'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$cmd = 'set PIP_INDEX_URL=https://pypi.tuna.tsinghua.edu.cn/simple&& set IDF_PYTHON_ENV_PATH=C:\Espressif\tools\python\v6.1\venv&& "C:\Users\Administrator\AppData\Local\Programs\Python\Python313\python.exe" "D:\software\Espressif-6.1\v6.1\esp-idf\tools\idf_tools.py" --non-interactive install-python-env'
$p = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', $cmd -WindowStyle Hidden -RedirectStandardOutput (Join-Path $logDir 'pyenv_sync3.log') -RedirectStandardError (Join-Path $logDir 'pyenv_sync3_err.log') -PassThru
Write-Output ("SYNC_PID=" + $p.Id)
