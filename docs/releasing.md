<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
# Releasing the desktop apps

Status: prepared, not released. AGENTS.md rule 6 applies: do not publish a
download link, a signed build or a store entry while issue #84 is open.

## What a user gets

| Platform | File | Install | Update | Uninstall |
| --- | --- | --- | --- | --- |
| macOS (Apple silicon and Intel) | `Buuz-<version>-macos.pkg` | Open the package. It installs the input method and the Buuz app. | Open the new package. It quits the old copy and replaces it. | Run `Buuz-uninstall.command` (same script as `macos/uninstall.sh`) |
| Windows x64 | `Buuz-<version>-windows-x64.exe` | Run the installer. It needs administrator rights. | Run the new installer. The `AppId` stays the same. | Settings > Apps > Buuz 2.0 |
| Windows ARM64 | `Buuz-<version>-windows-arm64.exe` | Same as x64. It carries the ARM64X forwarder. | Same as x64. | Same as x64 |

Both macOS and Windows builds are unsigned until launch (project decision).
macOS shows a Gatekeeper warning: right-click the package, then Open.
Windows shows a SmartScreen warning: More info, then Run anyway.

## Make the files

1. Make sure the `windows` workflow passed on `main` in the last 14 days.
2. Open Actions > `release` > Run workflow. Enter the version.
3. The job builds the macOS package, installs and uninstalls it on the
   runner, and gets the Windows installers from the `windows` run.
4. Download the `buuz-release-bundle` artifact. It holds the four files and `SHA256SUMS`.

The workflow publishes nothing. The input `publish` makes a draft GitHub
release, and the job stops while issue #84 is open.

## Open items for the maintainer

- Windows signing (SignPath or Microsoft Store) and macOS signing plus
  notarization ($99 per year, Apple Developer). Until then, keep the warnings above in the install text.
- Update check inside the apps (Sparkle on macOS, winget on Windows) is not built.
  Users update by installing the new file.
- The download buttons on the website wait for issue #84.
