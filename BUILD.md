# Build Wasteland Deck on Windows

## Requirements

Use Windows x64, Visual Studio 2022 with Desktop development with C++, MSVC v143, a Windows SDK with the resource compiler, and CMake 3.21 or newer. Python 3.10 or newer is needed only for packaging. No Python packages, game SDK download, CommonLibF4 checkout, Git submodule or game installation is required for the standard build and tests.

## Compile and run tests

Open PowerShell in the directory containing CMakeLists.txt. When starting with the source ZIP, enter its single top-level folder.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Stop on a nonzero exit code. The plugin is `build/Release/WastelandDeck.dll`. This is an MSVC x64 build with a static Release runtime, UTF-8 C++ sources and version information in `src/version.rc`. CTest loads the DLL and checks the exports. Its test executable compiles the same translation unit with synthetic engine responses. It runs card, save and UI checks. A second process checks a synthetic MCM override in an isolated build subdirectory. Generated bitmaps and temporary test settings stay under the build directory. It does not run Fallout 4.

For the optional checks, use a Windows session with desktop composition. Set `FALLOUT4_EXE` and `WD_ADDRESS_DB` in your shell to the full paths of your own Steam 1.11.240.0 executable and the corresponding `version-1-11-240-0.bin`. With MO2, point to the mod's physical database. Do not commit these paths.

```powershell
Push-Location build
try {
    & .\Release\checks.exe --verify $env:FALLOUT4_EXE $env:WD_ADDRESS_DB
    if ($LASTEXITCODE) { throw "Runtime validation failed" }
    & .\Release\checks.exe --window
    if ($LASTEXITCODE) { throw "Window test failed" }
} finally {
    Pop-Location
}
```

The first command maps the game read-only without execution, checks the relocation table and uses a mock image to exercise mismatch handling. Use the stated version only. The second opens a disposable test window and a simulated input layer. Neither confirms hook coexistence or save safety in a running game.

## Package

```powershell
python -B scripts/package.py --build build --out dist
Get-FileHash dist\*.zip -Algorithm SHA256
```

The script reads an explicit list from the repository and build output. It checks card defaults, MCM keys, the release image, archive CRCs, paths and each member. It produces the MO2 and bilingual disclaimer ZIPs. To create a source ZIP from a tagged checkout, use the corresponding Git tag and avoid private or untracked files.

```powershell
git archive --format=zip --prefix=Fallout4-WastelandDeck-v0.4.1-beta/ -o dist/WastelandDeck-v0.4.1-beta-Source.zip v0.4.1-beta
```

A downloaded source archive has no Git history. The two earlier steps work without Git. Archive and DLL hashes can differ across recompilations because of tool versions and PE metadata. Verify the original download before extracting it.

## Release checklist

Check the version in CMake, the resource file, F4SE metadata and startup line, packaging script and release text. Keep the co-save ID, published record layouts and card IDs stable. Test from a clean source extraction. Test gameplay on a separate profile using the [manual checks](CONTRIBUTING.md). Publish the corresponding source with a binary release.
