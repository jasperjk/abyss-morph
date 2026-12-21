@echo off
setlocal
cd /d "%~dp0"
echo ABYSS NEXUS 008 / Desktop and phone
echo Use a trusted private network. Keep both links private.
echo Close this window to stop the session.
echo.
py -3 -B -c "import sys;sys.exit(sys.version_info < (3,9))" >nul 2>&1
if not errorlevel 1 (
    py -3 -B REMOTE.py
    goto end
)
python -B -c "import sys;sys.exit(sys.version_info < (3,9))" >nul 2>&1
if not errorlevel 1 (
    python -B REMOTE.py
    goto end
)
echo Python 3.9 or newer is required. See README.md.
:end
pause
