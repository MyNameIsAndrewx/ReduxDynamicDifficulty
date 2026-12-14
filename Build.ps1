param(
    [string]$vcvars = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
)

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

if (!(Test-Path $vcvars)) {
    throw "Visual Studio C++ Build Tools not found."
}

function Invoke-BuildCommand {
    param([string]$Command)

    cmd.exe /c "call `"$vcvars`" && $Command"

    if ($LASTEXITCODE -ne 0) {
        throw "Compilation failed: $Command"
    }
}

New-Item -ItemType Directory -Force `
    build, build\minhook, build\tests |
    Out-Null

Write-Host "`n=== BUILDING MINHOOK ===" -ForegroundColor Cyan

Invoke-BuildCommand (
    "cl /nologo /c /O2 /MT " +
    "/I third_party\minhook\include " +
    "/Fo:build\minhook\ " +
    "third_party\minhook\src\buffer.c " +
    "third_party\minhook\src\hook.c " +
    "third_party\minhook\src\trampoline.c " +
    "third_party\minhook\src\hde\hde32.c"
)

Invoke-BuildCommand (
    "lib /nologo /OUT:build\minhook\MinHook.x86.lib " +
    "build\minhook\buffer.obj " +
    "build\minhook\hook.obj " +
    "build\minhook\trampoline.obj " +
    "build\minhook\hde32.obj"
)

Write-Host "`n=== RUNNING TESTS ===" -ForegroundColor Cyan

$tests = Get-ChildItem "tests" -File -Filter "*.cpp"

foreach ($test in $tests) {
    $name = $test.BaseName

    Invoke-BuildCommand (
        "cl /nologo /std:c++20 /EHsc /O2 /MT " +
        "/I src\engine /I src\engine\core " +
        "tests\$($test.Name) " +
        "/Fe:build\tests\$name.exe " +
        "/Fo:build\tests\$name.obj"
    )

    & ".\build\tests\$name.exe"

    if ($LASTEXITCODE -ne 0) {
        throw "Test failed: $name"
    }
}

Write-Host "`n=== BUILDING RDD ENGINE ===" -ForegroundColor Cyan

Invoke-BuildCommand (
    "cl /nologo /std:c++20 /EHsc /O2 /MT /LD " +
    "/I src\engine /I third_party\minhook\include " +
    "/Fo:build\ " +
    "src\engine\unified\Unified.cpp " +
    "src\engine\unified\TopSpeedHook.cpp " +
    "src\engine\unified\PoliceHook.cpp " +
    "src\engine\unified\TimeTrialHook.cpp " +
    "src\engine\unified\TrafficHook.cpp " +
    "/link build\minhook\MinHook.x86.lib " +
    "/OUT:build\ReduxDynamicDifficulty.asi"
)

Write-Host "`nPASS: RDD engine built successfully" -ForegroundColor Green
Write-Host "Tests passed: $($tests.Count)"

Get-Item "build\ReduxDynamicDifficulty.asi" |
    Select-Object Name, Length

Get-FileHash "build\ReduxDynamicDifficulty.asi"
