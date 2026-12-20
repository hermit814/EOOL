@echo off
cd /d "%~dp0"
gh auth login
git config --global user.name "hermit814"
git config --global user.email "jdohrman2001@gmail.com"
set /p COMMIT_MSG="Enter commit message: "
if "%COMMIT_MSG%"=="" set COMMIT_MSG=Update files
git add .
git commit -m "%COMMIT_MSG%"
git push

pause
