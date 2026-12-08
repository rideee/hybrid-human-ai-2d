@echo off
setlocal
cd /d "%~dp0"
if not exist "build\vs2022-platformer-release\Release\engine_platformer.exe" (
    echo Release game not found. Run: cmake --workflow --preset vs2022-platformer-release
    pause
    exit /b 1
)
if not exist "build\vs2022-platformer-release\platformer.hha" (
    echo Asset archive not found. Run: cmake --workflow --preset vs2022-platformer-release
    pause
    exit /b 1
)
"build\vs2022-platformer-release\Release\engine_platformer.exe" --pack "build\vs2022-platformer-release\platformer.hha"
