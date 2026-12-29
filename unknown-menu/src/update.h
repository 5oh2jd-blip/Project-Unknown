// Project Unknown - in-game update check and installer from GitHub releases.
#pragma once
#include <string>

namespace update {
// asiPath = full path of the loaded ProjectUnknown.asi; dataDir = ...\Project Unknown\ (ends with a slash).
void init(const std::wstring& asiPath, const std::wstring& dataDir);
// Starts a background check. Returns false when a check or install is already running.
bool checkAsync();
// Starts download and install of the latest release in the background. Returns false when busy.
bool installAsync();
bool busy();
// True after Check for Updates found a newer release, until an install finishes or a check says no.
bool available();
// Call each menu frame: returns a finished task's message for the status line, or null.
const char* tick();
}  // namespace update
