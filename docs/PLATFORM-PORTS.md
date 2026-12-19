# Vishwa: native platform architecture

## Shared contract

Keep the portable C++17 engine, layout data, Unicode scalar output, numeral options,
and m17n regression fixtures in src/ and tests/. The engine emits committed text
and replacement preedit. It does not own GUI, platform registration, global hooks,
or file/network services. Keep identifiers, layout and Unicode output stable.

## Platform adapters

- Windows: retain the existing TSF service and per-user profile activation. The Inno
  Setup installer remains Windows-specific, independent of the typing core.
- macOS: planned Objective-C++ adapter using InputMethodKit (IMKServer and
  IMKInputController). Translate native hardware keys/modifiers and use the client
  marked-text/commit APIs. Package with native macOS tools; confirm signing,
  notarization, permissions, Apple Silicon and Intel support separately.
- BSD: start with FreeBSD as the reference target, after confirming desktop input
  framework availability. Evaluate Fcitx5 or IBus integration and build an adapter
  against the selected host interface. Package through the appropriate ports/pkg
  workflow. Other BSDs require their own build and real-desktop acceptance tests.

## Acceptance gates

Portable engine and keymap suite must pass unchanged on each target. Native adapter
tests must verify focus changes, preedit placement, cancellation, keyboard shortcuts,
secure fields, and application compatibility. Establish typing latency, memory and
install/uninstall metrics independently per platform. Keep all typing offline and
avoid a shared web runtime or background helper unless a host framework requires one.

Status: Windows exists; macOS and BSD are planned, not yet built or tested.
