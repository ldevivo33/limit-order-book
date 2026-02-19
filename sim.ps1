$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$bin  = Join-Path $root 'toolchain\winlibs\mingw64\bin'
if (-not (Test-Path $bin)) {
    throw "Toolchain not found at $bin. Download winlibs and unzip to toolchain/winlibs."
}
$env:PATH = "$bin;$env:PATH"
$gpp = Join-Path $bin 'g++.exe'

& $gpp -std=c++17 -O2 (Join-Path $root 'lob.cpp') (Join-Path $root 'sim.cpp') -o (Join-Path $root 'lob_sim.exe')
& (Join-Path $root 'lob_sim.exe')
