# Marathi Typewriter — native Windows IME

Test version **0.2.1**. Taktak / टकाटक is a temporary working name, not the final product brand.

Native C++17 TSF text service for Windows x64, including x86 and x64 DLLs for both application architectures. Traditional Godrej/Remington-based physical layout; Unicode composition, Devanagari numerals by default, Western digit preference, Normal/Shift punctuation and Caps Lock English/symbol mode. Offline; no hooks, network, accounts, typed-text logging or separate resident service.

## Download

[Download the installer from GitHub Releases](https://github.com/avinashrautai/takatak/releases). Select the newest **0.2.1 test prerelease** and download `Taktak-0.2.1-Test-Setup-x64.exe`. The matching source ZIP, SHA256SUMS.txt and VALIDATION.txt accompany it. [Build history](https://github.com/avinashrautai/takatak/actions/workflows/windows-ime.yml).

These builds are unsigned. Automated Windows CI is required before publication; Windows 10 real-application acceptance and production signing remain separate release gates. Do not describe CI as a Windows 10 end-user test.

## Install and type

1. Run setup on Windows x64; administrator approval is needed for installation. An existing English keyboard should remain enabled.
2. Setup registers the two DLL architectures and enables the profile for the original current user. Open **Taktak Settings** from Start if setup cannot enable your profile, and click **Enable Marathi profile for me**.
3. Add **Marathi (India)** in Windows Language settings if it is missing. Choose **Taktak - Marathi Typewriter** using **Win + Space**. Sign out and in if Windows has not refreshed its input list.
4. Turn **Caps Lock OFF**, open Notepad and type `ejkBh 1234`: expected **मराठी १२३४**.
5. Open **Keyboard layout** in Settings for the full offline Normal/Shift reference. Caps Lock ON enables English and the remaining symbols. Devanagari digits are the default; changing the numeral setting requires switching away from this IME and back in the target app.

Uninstall through Apps & features after switching to another keyboard and closing applications using the IME. Setup can ask you to close affected programs during reinstall/upgrade. Reboot if Windows requests it. Settings and the HTML reference run only when opened.

## Build and verify

Use Visual Studio 2022 C++ tools, a Windows SDK, CMake and Inno Setup 6.3+. Run `build-windows.ps1` for both architectures, core/physical-key/COM tests and packaging. `-NoInstaller` skips packaging.

On disposable Windows CI, `tests/test-installer.ps1 -AllowMachineChanges` checks fresh install, reinstall, both registry views, per-user profile enablement, registered COM activation, installed native typing through real Windows TSF document/range/edit-session objects, and clean uninstall. It refuses to overwrite an existing installation. It does not automate Notepad, Word, Chrome or the user's laptop.

The installer includes its matching source ZIP and third-party license notices. See docs/WINDOWS-TESTS.md for remaining acceptance tests and docs/THIRD-PARTY.md for attribution. Password/secure/console and modern application compatibility are not established by CI; unvalidated capability categories are not advertised.
