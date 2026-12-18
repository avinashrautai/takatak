# SignPath Foundation — application and integration checklist

Application page: https://signpath.org/apply

**Status: not submitted; approval and provider-side configuration pending.**

Project: Vishwa Marathi Typing Tool (विश्व), native Windows Marathi Typewriter IME. Public source repository: https://github.com/avinashrautai/takatak. Maintainer: Avinash Raut. Offline Unicode input method, no accounts, no telemetry, no resident helper service. It adapts m17n's Godrej/Remington keymap data under LGPL-2.1-or-later; the composition engine and Windows TSF integration are independently implemented.

Before applying: LGPL-2.1-or-later is selected by the project owner; ensure license and policy are present on the default branch, confirm rights and MFA, provide the maintained project's actual release/download page, and describe its current state honestly. The latest Vishwa RC is a CI artifact; previous Taktak test releases are public. Ask SignPath whether the new Vishwa name/candidate and Inno-generated uninstaller qualify. Do not claim downloads, reputation, approval or public releases that do not exist.

After approval: use GitHub.com as trusted build system and link the project. Grant SignPath's GitHub App access only to this repository when approved by the owner. Create two artifact configurations, slugs vishwa-payload and vishwa-setup, from the XML files next to this guide; verify provider schema/metadata against actual artifact samples. Configure a manual-approval signing policy for the approved certificate. Store submitter API token only as GitHub secret SIGNPATH_API_TOKEN (never paste it in chat, source, or logs). Set repository variables SIGNPATH_ORGANIZATION_ID, SIGNPATH_PROJECT_SLUG, SIGNPATH_POLICY_SLUG and SIGNPATH_CERT_THUMBPRINT from the approved account. Use the pinned SignPath Action from the workflow, verify signatures and run the installed TSF tests.

The preparation workflow can run without any provider secrets; an explicit manual dispatch with sign=true is required to submit signing requests. The workflow needs to be present on the default branch before manual dispatch is available. Two owner approvals may be required. No auto-publication. The final signed RC still requires Windows 10 acceptance, Store name reservation and Store certification.

Official references: https://signpath.org/terms and https://docs.signpath.io/trusted-build-systems/github.
