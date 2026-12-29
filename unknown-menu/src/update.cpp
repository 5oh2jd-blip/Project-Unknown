// Project Unknown - in-game update check and installer.
// Reads the latest release of https://github.com/whosjono/Project-Unknown with WinHTTP.
// The install asset is ProjectUnknown-<version>.zip (ProjectUnknown.asi + Project Unknown\ folder).
// The current ASI is renamed to .old and the new one is moved into its place; the new data files are copied
// over the data folder. Settings are not touched. A game restart loads the new ASI.
#include "update.h"

#include <windows.h>
#include <winhttp.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "version.h"

extern void logGame(const char* text);

namespace update {
namespace {

const wchar_t* kApiUrl = L"https://api.github.com/repos/whosjono/Project-Unknown/releases/latest";
const wchar_t* kRepoDownloadBase = L"https://github.com/whosjono/Project-Unknown/releases/download/";

std::wstring g_asiPath;
std::wstring g_dataDir;
std::wstring g_latestTag;
std::wstring g_latestVersion;
std::wstring g_downloadUrl;

volatile LONG g_task = 0;  // 0 idle, 1 check, 2 install
volatile LONG g_done = 0;
DWORD g_httpStatus = 0;  // last HTTP status from httpGet (0 = no response)
ULONGLONG g_closeAt = 0;  // tick count when the game closes after an update, 0 = no close
bool g_doneOk = false;
bool g_doneUpdate = false;
bool g_available = false;
char g_doneMsg[240] = {};

struct Version {
    int a = 0, b = 0, c = 0;
};

bool parseVersion(const std::string& text, Version* out) {
    size_t i = 0;
    if (i < text.size() && (text[i] == 'v' || text[i] == 'V')) ++i;
    int parts[3] = {0, 0, 0};
    int n = 0;
    while (i < text.size() && n < 3) {
        if (text[i] < '0' || text[i] > '9') break;
        int v = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
            v = v * 10 + (text[i] - '0');
            if (v > 100000) v = 100000;
            ++i;
        }
        parts[n++] = v;
        if (i < text.size() && text[i] == '.') ++i;
        else break;
    }
    if (n == 0) return false;
    out->a = parts[0];
    out->b = parts[1];
    out->c = parts[2];
    return true;
}

int compareVersion(const Version& x, const Version& y) {
    if (x.a != y.a) return x.a < y.a ? -1 : 1;
    if (x.b != y.b) return x.b < y.b ? -1 : 1;
    if (x.c != y.c) return x.c < y.c ? -1 : 1;
    return 0;
}

std::string narrow(const std::wstring& s) {
    if (s.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return std::string();
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], n, nullptr, nullptr);
    return out;
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], n);
    return out;
}

// Finds "key": "value" in a JSON text, starting at pos. Returns false when the key is missing.
bool jsonString(const std::string& json, const char* key, size_t from, size_t* endPos, std::string* out) {
    const std::string pattern = std::string("\"") + key + "\"";
    size_t p = json.find(pattern, from);
    if (p == std::string::npos) return false;
    p = json.find(':', p + pattern.size());
    if (p == std::string::npos) return false;
    p = json.find('"', p + 1);
    if (p == std::string::npos) return false;
    ++p;
    std::string value;
    while (p < json.size()) {
        const char c = json[p++];
        if (c == '\\' && p < json.size()) {
            const char e = json[p++];
            if (e == 'n') value.push_back('\n');
            else if (e == 't') value.push_back('\t');
            else value.push_back(e);
        } else if (c == '"') {
            if (endPos) *endPos = p;
            *out = value;
            return true;
        } else {
            value.push_back(c);
        }
    }
    return false;
}

// GET url. Writes the body to bodyOut or saves it to savePath. Follows redirects.
bool httpGet(const wchar_t* url, std::string* bodyOut, const std::wstring* savePath) {
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {};
    wchar_t path[4096] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = static_cast<DWORD>(sizeof(host) / sizeof(host[0]));
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
    if (!WinHttpCrackUrl(url, 0, 0, &uc)) return false;

    HINTERNET session = WinHttpOpen(L"ProjectUnknown-Updater/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    HINTERNET connect = WinHttpConnect(session, host, uc.nPort, 0);
    if (!connect) {
        WinHttpCloseHandle(session);
        return false;
    }
    const DWORD flags = uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request) {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }
    WinHttpAddRequestHeaders(request, L"User-Agent: ProjectUnknown-Updater/1.0\r\nAccept: */*\r\n",
                             static_cast<DWORD>(-1), WINHTTP_ADDREQ_FLAG_ADD);
    // GitHub release downloads redirect to another host; follow redirects.
    DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy));
    g_httpStatus = 0;
    bool ok = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) != FALSE;
    if (ok) ok = WinHttpReceiveResponse(request, nullptr) != FALSE;
    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (ok) {
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
        g_httpStatus = status;
        if (status != 200) ok = false;
    }

    HANDLE file = INVALID_HANDLE_VALUE;
    if (ok && savePath) {
        file = CreateFileW(savePath->c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) ok = false;
    }
    while (ok) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request, &avail)) {
            ok = false;
            break;
        }
        if (avail == 0) break;
        char buf[8192];
        const DWORD want = avail < sizeof(buf) ? avail : static_cast<DWORD>(sizeof(buf));
        DWORD got = 0;
        if (!WinHttpReadData(request, buf, want, &got) || got == 0) {
            ok = false;
            break;
        }
        if (bodyOut) {
            if (bodyOut->size() + got > 1024 * 1024) {
                ok = false;
                break;
            }
            bodyOut->append(buf, got);
        } else if (file != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            if (!WriteFile(file, buf, got, &written, nullptr) || written != got) {
                ok = false;
                break;
            }
        }
    }
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return ok;
}

bool fileExists(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

void deleteTree(const std::wstring& dir) {
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            const std::wstring child = dir + L"\\" + fd.cFileName;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) deleteTree(child);
            else DeleteFileW(child.c_str());
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

std::wstring escapeApostrophe(const std::wstring& s) {
    std::wstring out;
    for (wchar_t c : s) {
        if (c == L'\'') out += L"''";
        else out.push_back(c);
    }
    return out;
}

bool extractZip(const std::wstring& zipPath, const std::wstring& destDir) {
    CreateDirectoryW(destDir.c_str(), nullptr);
    std::wstring cmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -Command \"";
    cmd += L"Expand-Archive -LiteralPath '";
    cmd += escapeApostrophe(zipPath);
    cmd += L"' -DestinationPath '";
    cmd += escapeApostrophe(destDir);
    cmd += L"' -Force\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    std::wstring mutableCmd = cmd;
    if (!CreateProcessW(nullptr, &mutableCmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
        return false;
    const DWORD wait = WaitForSingleObject(pi.hProcess, 60000);
    DWORD code = 1;
    if (wait == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    else TerminateProcess(pi.hProcess, 1);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return wait == WAIT_OBJECT_0 && code == 0;
}

bool installFiles(const std::wstring& extractDir, std::string* msg) {
    // Data files first (fonts and background): they can be overwritten while the game runs.
    CreateDirectoryW(g_dataDir.c_str(), nullptr);
    const std::wstring srcData = extractDir + L"\\Project Unknown";
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((srcData + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
        *msg = "Update zip has no Project Unknown data folder.";
        return false;
    }
    int copied = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const std::wstring src = srcData + L"\\" + fd.cFileName;
        const std::wstring dst = g_dataDir + fd.cFileName;
        if (CopyFileW(src.c_str(), dst.c_str(), FALSE)) ++copied;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (copied < 1) {
        *msg = "Could not write the data files.";
        return false;
    }

    const std::wstring newAsi = extractDir + L"\\ProjectUnknown.asi";
    if (!fileExists(newAsi)) {
        *msg = "Update zip has no ProjectUnknown.asi.";
        return false;
    }
    if (g_asiPath.empty()) {
        *msg = "Update installed data files, but the plugin path is unknown.";
        return false;
    }
    const std::wstring oldAsi = g_asiPath + L".old";
    DeleteFileW(oldAsi.c_str());
    if (!MoveFileExW(g_asiPath.c_str(), oldAsi.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        *msg = "Could not rename the old plugin file. Close the game and try again.";
        return false;
    }
    // The temp folder is often on C: while the game is on another drive; CopyFileW works across drives.
    if (!CopyFileW(newAsi.c_str(), g_asiPath.c_str(), FALSE)) {
        MoveFileExW(oldAsi.c_str(), g_asiPath.c_str(), MOVEFILE_REPLACE_EXISTING);
        char dbg[200];
        std::snprintf(dbg, sizeof(dbg), "update: CopyFile to plugin failed (error %lu)", static_cast<unsigned long>(GetLastError()));
        logGame(dbg);
        *msg = "Could not put the new plugin file in place.";
        return false;
    }
    if (!DeleteFileW(oldAsi.c_str())) {
        MoveFileExW(oldAsi.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
    char buf[200];
    std::snprintf(buf, sizeof(buf), "update: installed new plugin and %d data file(s)", copied);
    logGame(buf);
    return true;
}

bool fetchLatest(std::string* err) {
    std::string body;
    if (!httpGet(kApiUrl, &body, nullptr)) {
        *err = "Could not reach GitHub. Check your internet connection.";
        return false;
    }
    std::string tag;
    if (!jsonString(body, "tag_name", 0, nullptr, &tag) || tag.empty()) {
        *err = "GitHub answer had no version tag.";
        return false;
    }
    g_latestTag = widen(tag);
    std::wstring ver = g_latestTag;
    if (!ver.empty() && (ver[0] == L'v' || ver[0] == L'V')) ver.erase(0, 1);
    g_latestVersion = ver;

    const std::wstring assetName = L"ProjectUnknown-" + ver + L".zip";
    const std::string assetNameUtf8 = narrow(assetName);
    std::wstring url;
    // Find the asset entry with this name, then its browser_download_url.
    size_t p = body.find("\"name\":\"" + assetNameUtf8 + "\"");
    if (p == std::string::npos) p = body.find("\"name\": \"" + assetNameUtf8 + "\"");
    if (p != std::string::npos) {
        std::string raw;
        if (jsonString(body, "browser_download_url", p, nullptr, &raw)) url = widen(raw);
    }
    if (url.empty()) {
        url = kRepoDownloadBase + g_latestTag + L"/" + assetName;
    }
    g_downloadUrl = url;
    return true;
}

DWORD WINAPI worker(LPVOID param) {
    const int kind = static_cast<int>(reinterpret_cast<intptr_t>(param));
    bool ok = false;
    bool found = false;
    std::string msg;
    std::string err;
    if (!fetchLatest(&err)) {
        char dbg[220];
        std::snprintf(dbg, sizeof(dbg), "update: check failed: %s (HTTP %lu)", err.c_str(), static_cast<unsigned long>(g_httpStatus));
        logGame(dbg);
        msg = err;
    } else {
        Version local{}, remote{};
        const bool localOk = parseVersion(PU_VERSION, &local);
        const bool remoteOk = parseVersion(narrow(g_latestVersion), &remote);
        if (!remoteOk || !localOk) {
            msg = "Could not read the GitHub version.";
        } else {
            found = compareVersion(remote, local) > 0;
            if (kind == 1) {
                g_available = found;
                ok = true;
                msg = found ? "Update found! Download now! v" + narrow(g_latestVersion) : std::string("No update needed.");
                char dbg[200];
                std::snprintf(dbg, sizeof(dbg), "update: installed %s, latest %s, update=%d", PU_VERSION,
                              narrow(g_latestVersion).c_str(), found ? 1 : 0);
                logGame(dbg);
            } else if (compareVersion(remote, local) < 0) {
                ok = true;
                g_available = false;
                msg = "Installed version is newer than the GitHub release.";
            } else {
                // Download even when the version is the same: this reinstalls or repairs the latest release.
                wchar_t tempPath[MAX_PATH] = {};
                GetTempPathW(MAX_PATH, tempPath);
                const std::wstring zipPath = std::wstring(tempPath) + L"ProjectUnknown-update.zip";
                const std::wstring extractDir =
                    std::wstring(tempPath) + L"ProjectUnknown-update-" + std::to_wstring(GetCurrentProcessId());
                DeleteFileW(zipPath.c_str());
                deleteTree(extractDir);
                char dbg[260];
                std::snprintf(dbg, sizeof(dbg), "update: downloading %s from %s", narrow(g_latestVersion).c_str(),
                              narrow(g_downloadUrl).c_str());
                logGame(dbg);
                if (!httpGet(g_downloadUrl.c_str(), nullptr, &zipPath)) {
                    std::snprintf(dbg, sizeof(dbg), "update: download failed (HTTP %lu)", static_cast<unsigned long>(g_httpStatus));
                    logGame(dbg);
                    msg = "Could not download the update from GitHub.";
                } else if (!extractZip(zipPath, extractDir)) {
                    logGame("update: unpack failed");
                    msg = "Could not unpack the update zip.";
                } else if (!installFiles(extractDir, &msg)) {
                    std::snprintf(dbg, sizeof(dbg), "update: install failed: %s", msg.c_str());
                    logGame(dbg);
                } else {
                    ok = true;
                    g_available = false;
                    msg = "Update installed! Game will now close, relaunch to enjoy the update!";
                    g_closeAt = GetTickCount64() + 3500;
                }
                DeleteFileW(zipPath.c_str());
                deleteTree(extractDir);
            }
        }
    }
    std::snprintf(g_doneMsg, sizeof(g_doneMsg), "%s", msg.c_str());
    g_doneOk = ok;
    g_doneUpdate = found;
    InterlockedExchange(&g_done, 1);
    return 0;
}

bool startTask(int kind) {
    if (InterlockedCompareExchange(&g_task, kind, 0) != 0) return false;
    InterlockedExchange(&g_done, 0);
    HANDLE t = CreateThread(nullptr, 0, worker, reinterpret_cast<LPVOID>(static_cast<intptr_t>(kind)), 0, nullptr);
    if (!t) {
        InterlockedExchange(&g_task, 0);
        return false;
    }
    CloseHandle(t);
    return true;
}

}  // namespace

void init(const std::wstring& asiPath, const std::wstring& dataDir) {
    g_asiPath = asiPath;
    g_dataDir = dataDir;
}

bool checkAsync() { return startTask(1); }
bool installAsync() { return startTask(2); }
bool busy() { return g_task != 0; }
bool available() { return g_available; }

const char* tick() {
    const char* out = nullptr;
    if (InterlockedCompareExchange(&g_done, 1, 1) == 1) {
        InterlockedExchange(&g_done, 0);
        InterlockedExchange(&g_task, 0);
        out = g_doneMsg;
    }
    if (g_closeAt != 0 && GetTickCount64() >= g_closeAt) {
        g_closeAt = 0;
        logGame("update: closing game to apply update");
        TerminateProcess(GetCurrentProcess(), 0);
    }
    return out;
}

}  // namespace update
