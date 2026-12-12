# Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
# Adapted for LavaLamp. Builds the simulator, runs the scripted demo and writes docs/images/*.
# Needs CMake, a C++17 compiler and ImageMagick (magick) on PATH.
$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$buildDir = Join-Path $repoRoot 'build'
$frameDir = Join-Path $PSScriptRoot 'frames'
$imageDir = Join-Path $repoRoot 'docs/images'
New-Item -ItemType Directory -Force -Path $imageDir | Out-Null

cmake -S $repoRoot -B $buildDir
if ($LASTEXITCODE) { throw 'CMake configure failed' }
cmake --build $buildDir --config Release
if ($LASTEXITCODE) { throw 'CMake build failed' }

$simExe = Join-Path $buildDir 'tools/simulator/Release/lamp_sim.exe'
if (-not (Test-Path -LiteralPath $simExe)) { $simExe = Join-Path $buildDir 'tools/simulator/lamp_sim.exe' }
& $simExe $frameDir
if ($LASTEXITCODE) { throw 'Simulation failed' }

# Main GIF: the device mock-up at 20 FPS, 75 % size.
$frames = 0..159 | ForEach-Object { Join-Path $frameDir ("frame-{0:D3}.ppm" -f $_) }
magick -delay 5 -loop 0 @frames -resize 75% -colors 96 -fuzz 2% -layers OptimizeTransparency (Join-Path $imageDir 'demo.gif')
if ($LASTEXITCODE) { throw 'GIF encoding failed' }

foreach ($still in @('lamp', 'flow', 'themes', 'device')) {
    magick (Join-Path $frameDir "$still.ppm") (Join-Path $imageDir "$still.png")
    if ($LASTEXITCODE) { throw "PNG encoding failed: $still" }
}
Get-ChildItem -LiteralPath $imageDir | Select-Object Name, Length
