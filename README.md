# Vishwa Marathi Typing Tool — native Windows IME

Release candidate **1.0.0 RC**, under the chosen working product name Vishwa Marathi Typing Tool (विश्व). Store reservation and trademark clearance remain pending.

Native C++17 TSF text service for Windows x64, including x86 and x64 DLLs for both application architectures. The traditional Godrej/Remington-based physical layout supports Unicode composition, Devanagari or Western numerals, and a Shift layer that can be held with Caps Lock. Offline; no hooks, network, accounts, typed-text logging or separate resident service.

## License

Vishwa is free and open-source software under [GNU LGPL-2.1-or-later](LICENSE). See the [license notice](LICENSE-NOTICE.md) and [third-party attributions](docs/THIRD-PARTY.md). The matching source archive is included with the installer.

## Download

[Download the installer from GitHub Releases](https://github.com/avinashrautai/takatak/releases). The existing test releases remain available; this branch produces the unsigned `Vishwa-1.0.0-RC-Setup-x64.exe` CI artifact, not a published release. The matching source ZIP, SHA256SUMS.txt and VALIDATION.txt accompany it. [Build history](https://github.com/avinashrautai/takatak/actions/workflows/windows-ime.yml).

These builds are unsigned. Automated Windows CI is required before publication; Windows 10 real-application acceptance and production signing remain separate release gates. Do not describe CI as a Windows 10 end-user test.

## Install and type

1. Run setup on Windows x64; administrator approval is needed for installation. An existing English keyboard should remain enabled.
2. Setup registers the two DLL architectures and enables the profile for the original current user. Open **Vishwa Settings** from Start if setup cannot enable your profile, and click **Enable Marathi profile for me**.
3. Add **Marathi (India)** in Windows Language settings if it is missing. Choose **Vishwa Marathi Typing Tool** using **Win + Space**. Sign out and in if Windows has not refreshed its input list.
4. Turn **Caps Lock OFF**, open Notepad and type `ejkBh 1234`: expected **मराठी १२३४**.
5. Setup uses a compact, centered, branded installation screen with system light/dark appearance, followed by progress and completion. Open **Typing guide and fonts** in Vishwa Settings or **Typing Guide, Keyboard and Fonts** in the Start menu for the installed offline guide, full 47-key Normal/Shift chart, practice sequences and optional official Unicode font links. With Caps Lock ON, Marathi keys use the Shift layer, including the symbols on the top number row. Use **Win + Space** for English. The numpad uses your selected numeral style. To apply a numeral setting change, switch away from this IME and back in the target app.

Uninstall through Apps & features after switching to another keyboard and closing applications using the IME. Setup can ask you to close affected programs during reinstall/upgrade. Reboot if Windows requests it. Settings and the HTML reference run only when opened.

## Build and verify

Use Visual Studio 2022 C++ tools, a Windows SDK, CMake and Inno Setup 6.7.1+. Run `build-windows.ps1` for both architectures, core/physical-key/COM tests and packaging. `-NoInstaller` skips packaging.

On disposable Windows CI, `tests/test-installer.ps1 -AllowMachineChanges` checks fresh install, reinstall, both registry views, per-user profile enablement, registered COM activation, installed native typing through real Windows TSF document/range/edit-session objects, and clean uninstall. It refuses to overwrite an existing installation. It does not automate Notepad, Word, Chrome or the user's laptop.

The installer includes its matching source ZIP and third-party license notices. See docs/WINDOWS-TESTS.md for remaining acceptance tests and docs/THIRD-PARTY.md for attribution. Password/secure/console and modern application compatibility are not established by CI; unvalidated capability categories are not advertised.

## Code signing policy and privacy

[Code signing policy (proposed, pending enrollment)](docs/CODE-SIGNING-POLICY.md) · [Privacy policy](docs/PRIVACY.md) · [SignPath application and integration checklist](docs/signpath/APPLICATION.md).

## Platform roadmap

The shared C++ typing engine is independent of Windows. See [native platform architecture](docs/PLATFORM-PORTS.md) for planned macOS and BSD adapters. These ports are not implemented yet.
