@echo off
echo Starting Distributed File System Demo
echo =====================================
echo.

REM Check if binaries exist
if not exist "name_server\bin\name_server.exe" (
    echo ERROR: Name Server not built. Run build_all.bat first.
    exit /b 1
)

if not exist "storage_server\bin\storage_server.exe" (
    echo ERROR: Storage Server not built. Run build_all.bat first.
    exit /b 1
)

if not exist "client_server\bin\client.exe" (
    echo ERROR: Client not built. Run build_all.bat first.
    exit /b 1
)

echo Starting Name Server on port 8080...
start "Name Server" cmd /k "cd name_server && bin\name_server.exe"
timeout /t 2 /nobreak > nul

echo Starting Storage Server (connecting to NS on port 8080)...
start "Storage Server" cmd /k "cd storage_server && bin\storage_server.exe -n 8080"
timeout /t 2 /nobreak > nul

echo.
echo All servers started! You can now run clients manually:
echo   cd client_server
echo   bin\client.exe
echo.
echo Press any key to start a client...
pause > nul

cd client_server
bin\client.exe
