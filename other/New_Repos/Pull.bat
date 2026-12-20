@echo off
echo Starting batch Git pull for all subdirectories...
echo ------------------------------------------------

:: Loop through every folder in the current directory
for /d %%g in (*) do (
    if exist "%%g\.git" (
        echo [Updating] %%g...
        pushd "%%g"
        git pull
        popd
        echo ------------------------------------------------
    )
)

echo All repositories updated!
pause
