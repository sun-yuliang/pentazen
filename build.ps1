#Requires -Version 7.0
param(
    [ValidateSet('debug', 'release', 'release-20')]
    [string]$Preset = 'debug',
    [ValidateSet('all', 'build', 'test', 'check', 'format', 'run')]
    [string]$Action = 'all'
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$buildDirectory = Join-Path $PSScriptRoot "out/build/$Preset"

if ($Action -eq 'run') {
    $engine = Join-Path $buildDirectory 'pbrain-PentaZen.exe'
    if ($MyInvocation.ExpectingInput) { $input | & $engine } else { & $engine }
    return
}

# Load the compiler environment only in a child process. A caller's working
# directory, PATH and active Python environment survive both success and failure.
if ($IsWindows -and $Preset -eq 'debug' -and !$env:VSCMD_VER -and $Action -in 'all', 'build') {
    & "$PSHOME/pwsh.exe" -NoProfile -NonInteractive -File "$PSScriptRoot/cmake/msvc.ps1" $Action
    return
}

Push-Location -LiteralPath $PSScriptRoot
try {
    if ($Action -in 'all', 'build') {
        $compiler = if ($Preset -eq 'debug') { 'cl.exe' } else { 'g++.exe' }
        $path = (Get-Command $compiler -CommandType Application | Select-Object -First 1).Source
        cmake --preset $Preset "-DCMAKE_CXX_COMPILER=$path"
        cmake --build --preset $Preset
    }
    if ($Action -eq 'format') { cmake --build --preset $Preset --target format }
    if ($Action -in 'all', 'check') { cmake --build --preset $Preset --target format-check }
    if ($Action -in 'all', 'test') { ctest --preset $Preset }
}
finally {
    Pop-Location
}
