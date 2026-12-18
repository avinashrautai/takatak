# Code signing policy

**Proposed policy — not currently enrolled in SignPath.** The intended service is SignPath.io, with code signing certificate by SignPath Foundation. This project has not been approved for the service and no signed package is claimed.

- Maintainer, committer, reviewer and intended signing approver: [Avinash Raut](https://github.com/avinashrautai), repository owner. The maintainer reviews external contributions and release changes. Signing approval is manual; MFA on GitHub and SignPath must be enabled and confirmed before enrollment.
- Trusted builds: GitHub-hosted Windows Actions runners, source checked out from this repository. Two separate requests sign the x86/x64 TSF DLLs, Settings executable and generated Inno uninstaller, then the installer. The signed child files must be embedded before the outer setup is signed.
- A signed result must have a valid Authenticode signature, expected certificate thumbprint, timestamp, matching release metadata, installed-file verification, and a SHA-256 manifest. No auto-publication of unsigned or signed candidates. Public distribution is a separate maintainer decision after Windows 10 acceptance and any Store requirements.
- [Privacy policy](PRIVACY.md). No typed text or telemetry is transmitted by the IME. Optional user-initiated font and documentation links open external sites.
- All work remains subject to the [SignPath Foundation conditions](https://signpath.org/terms). Update this policy to accurately attribute the service after approval.
