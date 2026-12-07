# Build C++ chess core into WebAssembly using Emscripten (emcmake + cmake)
$ErrorActionPreference = "Stop"

$RootDir = Split-Path -Parent $PSScriptRoot
$CppDir  = Join-Path $RootDir "cpp"
$BuildDir = Join-Path $CppDir "build-wasm"
$OutDir  = Join-Path $RootDir "frontend\public\wasm"

if (-not (Get-Command emcc -ErrorAction SilentlyContinue)) {
    Write-Error "Emscripten (emcc) not found in PATH. Run emsdk_env.ps1 / emsdk_env.bat first."
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

if (Get-Command cmake -ErrorAction SilentlyContinue) {
    New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null
    emcmake cmake -S $CppDir -B $BuildDir -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    cmake --build $BuildDir
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} else {
    Write-Host "CMake not found; invoking em++ directly..."
    em++ -std=c++17 -O2 -I"$CppDir\include" `
        "$CppDir\src\Position.cpp" `
        "$CppDir\src\Move.cpp" `
        "$CppDir\src\Board.cpp" `
        "$CppDir\src\MoveGenerator.cpp" `
        "$CppDir\src\GameState.cpp" `
        "$CppDir\src\bindings.cpp" `
        --bind `
        -sWASM=1 `
        -sMODULARIZE=1 `
        -sEXPORT_NAME=createChessModule `
        -sALLOW_MEMORY_GROWTH=1 `
        -sENVIRONMENT=web `
        -o "$OutDir\chess_core.js"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "WebAssembly build complete: $OutDir\chess_core.js & $OutDir\chess_core.wasm"
