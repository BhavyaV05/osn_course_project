@echo off
echo ========================================
echo Building Distributed File System
echo ========================================

echo.
echo [1/3] Building Name Server...
cd name_server
if not exist "bin" mkdir bin
gcc -Wall -Wextra -pthread -std=c99 -Iinclude src/name_server.c -o bin/name_server.exe -lws2_32
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Name Server build failed
    cd ..
    exit /b 1
)
echo Name Server built successfully!
cd ..

echo.
echo [2/3] Building Storage Server...
cd storage_server
if not exist "bin" mkdir bin
gcc -Wall -Wextra -pthread -std=c99 -Iinclude src/*.c main.c -o bin/storage_server.exe -lws2_32
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Storage Server build failed
    cd ..
    exit /b 1
)
echo Storage Server built successfully!
cd ..

echo.
echo [3/3] Building Client...
cd client_server
if not exist "bin" mkdir bin
gcc -Wall -Wextra -std=c99 -Iinclude source/*.c -o bin/client.exe -lws2_32
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Client build failed
    cd ..
    exit /b 1
)
echo Client built successfully!
cd ..

echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo.
echo To run the system:
echo   1. Start Name Server:    name_server\bin\name_server.exe
echo   2. Start Storage Server: storage_server\bin\storage_server.exe -n 8080
echo   3. Start Client:         client_server\bin\client.exe
echo.
