@echo off
cd /d "%~dp0"
git config --global user.name "hermit814"
git config --global user.email "jdohrman2001@gmail.com"
gh auth login
set /p REPO_NAME="Enter new GitHub repository name: "
set /p VISIBILITY="Visibility (public or private) [default: private]: "
if "%VISIBILITY%"=="" set VISIBILITY=private

echo.
echo Initializing local Git repository...
git init
git add .
git commit -m "Initial commit"
git branch -M main

echo.
echo Creating repository on GitHub and pushing files...
gh repo create "%REPO_NAME%" --%VISIBILITY% --source=. --remote=origin --push
git remote -v
echo.
echo Done!
pause
