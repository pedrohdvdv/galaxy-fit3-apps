@echo off
setlocal
cd /d "%~dp0"
if exist ".arm\bin\arm-none-eabi-gcc.exe" set "PATH=%CD%\.arm\bin;%PATH%"
if exist ".venv\Scripts\python.exe" set "PATH=%CD%\.venv\Scripts;%PATH%"
set "F3X=fit3-toolkit\src\f3x\build_f3x.py"
for %%J in (2048 jogo_velha doom katita) do (
  python -I "%F3X%" "jogos\%%J\%%J.c" "compilados\%%J.f3x" --icon "jogos\%%J\icone.png" || exit /b 1
  python -I "%F3X%" --check "compilados\%%J.f3x" || exit /b 1
)
for %%F in ("compilados\doom.f3x" "compilados\katita.f3x") do if %%~zF GEQ 32000 (
  echo ERRO: %%~nxF tem %%~zF bytes. Limite: 31999.
  exit /b 1
)
if /i "%~1"=="testar" (
  python -I testes\logica.py || exit /b 1
  python -I testes\pulseira.py || exit /b 1
  python -I testes\katita_unidades.py || exit /b 1
  python -I testes\katita.py || exit /b 1
)
exit /b 0
