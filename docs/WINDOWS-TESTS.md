# Windows validation

## Automated checks (required for each release-candidate installer)

GitHub Actions uses Windows Server 2022 x64. It builds both x86 and x64 DLLs, settings and test executables with MSVC and a Windows SDK.

- Core: Marathi letters, vowels, conjuncts, reph, prefix-i, numeral preference, punctuation, undo, cancellation and bounded composition.
- Physical keys: Normal/Shift positions, Caps Lock, shortcut/navigation passthrough, numpad and modifier classification.
- COM: exports, factory, interface identity and unloading.
- Installation: silent fresh install and reinstall; DLL paths in both COM registry views; current-user enablement; activation of installed x86/x64 COM servers; bundled reference and source.
- Native document integration: select the installed profile through Windows, route keys through ITfKeystrokeMgr, and edit an application-owned ITextStoreACP through the real Windows TSF context, range, composition and edit-session implementations. Test Marathi text/digits, reph, prefix-i, backspace, Escape, caret relocation, shortcuts, Caps Lock Shift-layer input, readonly documents and repeated typing.
- Clean uninstall: check both COM registry views, native profile queries, application files and uninstall entry.

The test text store has no graphical editor. These checks do not establish actual Notepad/Word/Chrome integration, Windows 10 installation, visual rendering or performance in those applications. VALIDATION.txt records the exact successful build's scope; logs are kept as a separate Actions artifact.

## Windows 10 acceptance — pending user test

Before release, type `dSj~;k lkj~;k nj~;k rj~gk dk;Z vkgsr vkgksr` in Notepad and Word with Nirmala UI or Mangal: **कैऱ्या साऱ्या दऱ्या तऱ्हा कार्य आहेत आहोत**. Verify no dotted circles with the stock font; report separately for experimental fonts. Confirm normal sustained typing, backspace, Win+Space, Caps Lock and fresh install/upgrade/uninstall.

Record OS build, installer SHA256, version and app used. Keep English input available.

1. Install normally, select the Marathi typewriter profile with Win+Space, Caps Lock OFF. In Notepad type `ejkBh 1234` -> **मराठी १२३४**; `fdZ` -> **र्कि**; `fDr` -> **क्ति**; `lw;Z` -> **सूर्य**.
2. With Caps Lock off, test Shift+2/3/4/9/0 → **@ # ₹ ( )**. With Caps Lock on, those keys should produce the same symbols. Press **G** with Caps Lock off for **ह** and on for **ळ**. Check the Marathi/Western digit setting after switching away and back, then select English with Win + Space and verify standard English Caps Lock behavior.
3. Test Backspace and Escape during composition; Backspace after Space; selected-text replacement; mouse caret movement; paste; undo; line breaks; fast/repeated input; switching input methods and application focus. No lost/duplicate characters or rewriting of stale text.
4. Repeat representative text in Chrome, Word x86/x64 where available, LibreOffice and BookMaker. Test shortcuts, numpad/Num Lock and readonly controls. Use dummy text only for any password/PIN checks. Secure desktops and consoles are outside the claimed compatibility baseline.
5. Test manual reinstall/upgrade, cancellation and uninstall with hosts closed; check language profile removal and that the existing English keyboard remains usable. Reboot if prompted.
6. Record startup/responsiveness and resource use in actual hosts. No numeric performance claim until measured.

## Production gate

Windows 10 real-app acceptance, final name confirmation and signing are pending. The code/build/package milestone and production release milestone must be reported separately.
