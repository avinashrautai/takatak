# Taktak / टकाटक — native Windows Marathi IME

Development version 0.2.0. Native C++17 TSF text service for Windows 10/11 x64, with x86 and x64 DLLs, Unicode composition, provisional Remington/Godrej keymap, Marathi digits by default, Western digit option, Caps Lock English/symbol mode, offline operation. No hooks, network, typed-text logging, account or resident background process.

## Download
[Windows installer (GitHub Releases)](https://github.com/avinashrautai/takatak/releases) — select a development prerelease and download Taktak-0.2.0-Development-Setup-x64.exe. Each successful main-branch build publishes a versioned prerelease with the EXE and SHA256SUMS.txt. Development releases are unsigned; manual Windows testing is still required.

[Windows build history](https://github.com/avinashrautai/takatak/actions/workflows/windows-ime.yml) — CI ZIP artifacts are temporary; use Releases for persistent downloads.

## Build
Run build-windows.ps1 on Windows with Visual Studio 2022 C++ tools, Windows SDK, CMake, and Inno Setup 6.3+. GitHub Actions builds both architectures, runs core and COM smoke tests, and packages an unsigned development setup into the workflow artifact. The installer must pass CI and manual Windows tests before it is called production-ready.

## Install a successful development build
Use setup on a disposable test system/account first. Setup registers both DLLs in their appropriate COM architecture and registers the Marathi TSF profile. Administrator approval is required for installation, not normal typing. Open Taktak Settings and click Enable Marathi profile for me. Add Marathi (India) in Windows Language settings if necessary, then Win+Space -> Taktak - Marathi Typewriter. If absent, sign out and in and record the issue. No manual registry editing required. Caps Lock off: Marathi. Caps Lock on: English/symbols. Change numeral setting, then switch away and back to reload.

Uninstall from Apps & features after switching to another keyboard and closing test applications. Reboot if requested. Development build is unsigned; do not disable system security to install. See docs/WINDOWS-TESTS.md for validation and docs/THIRD-PARTY.md for attribution. The portable preview was user-tested; native TSF runtime and registration still need testing. A green CI build alone does not prove them.
