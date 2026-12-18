# Production release gate — Vishwa Marathi Typing Tool

**Status:** feature freeze and release-candidate validation; not a production release.
The current native TSF x64 installer includes x86 and x64 text service DLLs. Preserve its working registration and offline architecture.

## Release gates

1. All existing engine, physical key, COM and installed TSF tests green on Windows CI; no changes to the approved Normal/Shift map. The explicit ra+halant+ya/ha alias selects Marathi eyelash ra, while the usual postfix reph remains unchanged.
2. Windows 10 x64 real-app acceptance: Word, Notepad and Chrome; sustained rapid typing, the documented Marathi corpus, Caps Lock, Win+Space, numeral styles, deletion, restart/reboot, reinstall/upgrade and clean uninstall. Test with a stock Devanagari font as well as any experimental font; compare Unicode if rendering differs. Do not promote based solely on Windows Server CI.
3. Chosen candidate name: Vishwa Marathi Typing Tool (विश्व), target 1.0.0, publisher Avinash Raut. Store name reservation and relevant trademark clearance remain pending before public publication. Keep the existing installer AppId and TSF identifiers to support upgrades. Include keyboard guide, source archive and third-party notices.
4. Obtain an appropriate trusted Authenticode certificate for the publisher. Microsoft Store Win32 EXE/MSI submission requires the installer and all PE files to be signed by a certificate chaining to the Microsoft Trusted Root Program; a self-signed certificate does not qualify. Azure Artifact Signing public-trust individual identity validation currently requires US or Canada location; India individual eligibility must not be assumed. Verify CA eligibility, fees, token/cloud signing and timestamp support before purchase.
5. Sign both architecture DLLs and Settings EXE **before** Inno Setup packs them; sign the installer and generated uninstaller through Inno Setup signing support; verify Authenticode status, correct publisher and timestamp for all deliverable PE files. Hash the final signed installer, not its unsigned precursor. Validate the exact signed installer on Windows 10 and CI.
6. Submit the signed Win32 installer through Partner Center only after explicit approval. Meet Microsoft Store installer requirements including HTTPS download URL, silent installation and uninstall, and required disclosures. Do not migrate to MSIX without proving both architecture TSF registration and application compatibility.

## Official references

- https://learn.microsoft.com/windows/apps/publish/publish-your-app/msi/app-package-requirements
- https://learn.microsoft.com/windows/apps/package-and-deploy/code-signing-options
- https://learn.microsoft.com/azure/artifact-signing/quickstart

No paid certificate purchase or Store submission is part of this candidate.

## Signing implementation (candidate)

For a Windows certificate provider that exposes a signing key through the current-user Windows certificate store, the build supports an explicit signed mode. This does not provision a certificate. Run after obtaining a trusted code-signing certificate, connecting its token or cloud provider, and confirming the CA's timestamp URL:

```powershell
.\build-windows.ps1 -RequireSigning -SignToolPath 'C:\path\to\signtool.exe' -SigningThumbprint '<certificate thumbprint>' -TimestampUrl 'https://<CA-approved RFC3161 endpoint>'
```

The command fails if the certificate/key is missing, or any signature/timestamp verification fails. Both DLLs and Settings EXE are signed before packaging; Inno signs Setup and the uninstaller. Hashes cover the final installer. A separate signed Windows acceptance run must verify installed binaries and uninstaller. Cloud services that do not expose a Windows certificate-store key require a provider-specific workflow. No credentials are placed in the repository.

Unsigned CI packages remain internal artifacts; automated publication of unsigned packages is disabled on this candidate branch. For signed installation tests, use the existing disposable Windows CI harness with `-AllowMachineChanges -RequireSigning -ExpectedThumbprint <thumbprint>`.
