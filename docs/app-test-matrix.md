# App test matrix for the desktop apps

Buuz shows the word as preedit until Space. Many apps handle preedit badly.
Use this list for the manual test in issue #84. It covers issues #164 (macOS)
and #165 (Windows).

## How to test one app

Do these steps in each app, with Buuz as the active keyboard.

1. Type `sain baina uu` and press Space. Expect `сайн байна уу`.
2. Type `geree` and look at the word before Space. Expect `гэрээ` in the
   preedit, in the right place, with an underline.
3. Press Backspace in the middle of a word. Expect the preedit to shrink.
4. Press Esc in the middle of a word. Expect Latin letters, with no leftover.
5. Click another place in the text during a word. Expect the word to commit
   or clear. It must not jump.
6. Switch to another keyboard during a word. Expect the word to commit.

Mark each cell **pass**, **fail** or **n/a**. Write the app version.
Write the failure in a new issue, and link it here.

## macOS

Test on Apple Silicon. Test on Intel if you have a machine.

| App type | Apps | Known risk |
| --- | --- | --- |
| Web fields | Safari, Chrome, Firefox | Preedit lost when the page re-renders |
| Terminals | Terminal, iTerm2 | Preedit drawn in the wrong place |
| Electron | VS Code, Slack, Discord, Obsidian | Candidate bar jumps, preedit leaks into the text |
| Chat | Messages, Telegram, Messenger | Own text engine |
| Office | Word, Pages | Autocorrect changes the committed word |
| System | Notes, TextEdit, Spotlight | Baseline |
| Secure fields | Any password field | macOS stops input methods here |

Also check these cases on macOS:

- A password field. Buuz must give Latin letters. It must not log or store
  anything.
- macOS 14.5 to 15. If Buuz stops after a long time, switch it off and on, and
  write the macOS version in the issue.

## Windows

Test on x64 and on ARM64.

| App type | Apps | Known risk |
| --- | --- | --- |
| Classic | Notepad (old and new), WordPad | Baseline |
| Chromium and Electron | Edge, Chrome, VS Code, Teams, Slack, Discord | Own TSF bridge. Preedit position and commit time differ |
| Terminals | Windows Terminal, console host | Weak TSF support |
| Office | Word, Outlook | Rich text and own autocorrect |
| UWP and WinUI | Settings search, Start search | Runs in an AppContainer |
| Secure fields | Any password field | The text service must step aside |
| Full screen | Games | Raw input. Buuz must not break the game |

## Automatic tests

| Platform | Covered in CI | Not covered |
| --- | --- | --- |
| macOS | One Cocoa text view (`macos/e2e`) | All apps in the tables above |
| Windows | One Rich Edit window (`windows/tests/e2e_typing.cpp`) | All apps in the tables above |

Adding more apps to the CI tests is a later step. Add an app only when the
runner can open it and read its text.

## If an app breaks preedit

The plan is a per-app "type without preedit" mode. Buuz commits each key as
Cyrillic at once and replaces the word at Space. It remembers the choice per
app (bundle ID on macOS, process name on Windows). Do not build it before a
test shows a real app that needs it.
