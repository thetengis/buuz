// SPDX-License-Identifier: MIT OR Apache-2.0
// Asks GitHub for the latest release, only when the user clicks "Check for
// updates". It sends nothing about the user and never runs in the text service.
#pragma once

#include <windows.h>

#include <string>

namespace buuz {

enum UpdateResult : int { kUpdateFailed = 0, kUpdateCurrent = 1, kUpdateNewer = 2 };

// Starts the check on a worker thread. When it ends, it posts `msg` to `notify`:
// wParam is an UpdateResult and lParam is a `new std::wstring` with the newer
// tag (empty if there is none). The receiver deletes it.
void update_check_async(HWND notify, UINT msg, const char* current_version);

}  // namespace buuz
