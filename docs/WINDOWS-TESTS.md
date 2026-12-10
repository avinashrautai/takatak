# Native IME validation (not executed yet)

On Windows 10 and 11 x64, use a disposable test machine or account. Keep an existing English keyboard enabled. Record OS build, setup SHA256, app version and failures.

1. Verify x64 and x86 COM export/factory tests in CI. Install setup; confirm both DLLs and correct registry architecture. Open Taktak Settings and enable current-user profile; add Marathi in Windows language settings if absent. Check Win+Space.
2. In new Notepad document, verify Marathi output: ejkBh -> मराठी; VdkVd -> टकाटक; fdZ -> र्कि; fDr -> क्ति; lw;Z -> सूर्य. Check 1234 -> १२३४. Check Shift+2,3,4,9,0. Verify Western numeral preference after switching input methods.
3. Repeat in desktop Word (x86 and x64 where available), Chrome, LibreOffice and BookMaker. Test rapid typing, repeated keys, backspace during active composition and after committing, Escape, selected-text replacement, mouse caret move, paste, undo, line breaks, switching languages and application focus. No lost/duplicated input or stale range rewriting.
4. Check Caps Lock, Shift+Caps, Ctrl/Alt/Win shortcuts, navigation keys, numpad and Num Lock. Verify read-only and password/PIN controls with declared scopes, and no secure-mode activation. Do not type real secrets during tests.
5. Test install, reinstall, upgrade, cancellation, and clean uninstall with hosts closed. Confirm English keyboard unaffected. Reboot if prompted. Check locked DLL handling and language profile removal.
6. Measure responsiveness and memory in representative hosts, not just standalone engine. No production release before successful runtime QA and signing.

The CI COM smoke test does not establish actual document integration or installation behavior. Console, secure, and some modern app surfaces are outside this unverified development baseline.
