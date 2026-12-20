@echo off
cd /d "%~dp0"

set /p COMMIT_MSG="Enter commit message: "
if "%COMMIT_MSG%"=="" set COMMIT_MSG=Update files

git add .
git commit -m "%COMMIT_MSG%"
git push

pause
