# Building Redux Dynamic Difficulty

## Requirements

- Windows
- Visual Studio 2022 C++ Build Tools
- MSVC x86 compiler
- Windows SDK
- PowerShell

## Building the engine

Run from the repository root:

    powershell -ExecutionPolicy RemoteSigned -File .\Build.ps1

The build script compiles MinHook, runs the automated
tests and builds the RDD engine.

## Output

    build\ReduxDynamicDifficulty.asi

## Validation

- Architecture: x86
- Automated engine tests: 28/28 passed
- Standalone engine compilation: verified

## Python configurator

    python -m venv .venv
    .\.venv\Scripts\python.exe -m pip install -r requirements.txt

The complete configurator and installer packaging
workflow is not yet verified as reproducible.

## Licensing

Original RDD code is licensed under MIT.

MinHook and other third-party components retain
their respective licenses.

No original game files are included or licensed
under the RDD project license.
