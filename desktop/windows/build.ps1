$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location -LiteralPath $taskRoot
$cmakePath=(Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmakePath) {
    $vswhere='C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $vsPath=& $vswhere -latest -products '*' -property installationPath
        $cmakePath=Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    }
}
if (-not $cmakePath -or -not (Test-Path -LiteralPath $cmakePath)) { throw 'CMake and the Visual C++ build tools are required.' }
& $cmakePath -S desktop/engine -B work/engine-win -A x64 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5'
if($LASTEXITCODE){throw 'Store configure failed'}
& $cmakePath --build work/engine-win --config Release --parallel 4
if($LASTEXITCODE){throw 'Store build failed'}
& work/engine-win/Release/sweep-store-tests.exe
if($LASTEXITCODE){throw 'Store integration tests failed'}
dotnet build desktop/windows -c Release --nologo
if($LASTEXITCODE){throw 'Windows app build failed'}
$check=Start-Process desktop/windows/bin/Release/net48/TabGroupSweep.exe -ArgumentList '--self-test' -Wait -PassThru -WindowStyle Hidden
if($check.ExitCode){throw 'Windows native bridge failed'}
