// Project Unknown - PlayStation pad reader (HID input reports only, read only).
#include "gamepad.h"

#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>

#include <atomic>
#include <string>
#include <vector>

namespace padhid {
namespace {

std::atomic<uint16_t> g_buttons{0};
std::atomic<int> g_lx{0};
std::atomic<int> g_ly{0};
std::atomic<ULONGLONG> g_last{0};

struct State {
    WORD buttons = 0;
    SHORT lx = 0, ly = 0;
};

WORD hatToDpad(BYTE hat) {
    static const WORD kHat[8] = {0x0001, 0x0001 | 0x0008, 0x0008, 0x0002 | 0x0008,
                                 0x0002, 0x0002 | 0x0004, 0x0004, 0x0001 | 0x0004};
    return hat < 8 ? kHat[hat] : 0;
}

SHORT axisX(BYTE v) { return SHORT(int(v) * 257 - 32768); }
SHORT axisY(BYTE v) { return SHORT(32767 - int(v) * 257); }

// PlayStation hat + face buttons -> XInput bits (cross = A, circle = B).
void sonyButtons(BYTE b0, BYTE b1, State& s) {
    WORD w = hatToDpad(b0 & 0x0F);
    if (b0 & 0x10) w |= 0x4000;  // square -> X
    if (b0 & 0x20) w |= 0x1000;  // cross -> A
    if (b0 & 0x40) w |= 0x2000;  // circle -> B
    if (b0 & 0x80) w |= 0x8000;  // triangle -> Y
    if (b1 & 0x01) w |= 0x0100;  // L1 -> LB
    if (b1 & 0x02) w |= 0x0200;  // R1 -> RB
    if (b1 & 0x10) w |= 0x0020;  // share -> Back
    if (b1 & 0x20) w |= 0x0010;  // options -> Start
    if (b1 & 0x40) w |= 0x0040;  // L3
    if (b1 & 0x80) w |= 0x0080;  // R3
    s.buttons = w;
}

// DualShock 4 layout: lx ly rx ry b0 b1 b2 l2 r2, from p.
void ds4Layout(const BYTE* p, State& s) {
    s.lx = axisX(p[0]);
    s.ly = axisY(p[1]);
    sonyButtons(p[4], p[5], s);
}

// DualSense full report: lx ly rx ry l2 r2 counter b0 b1 b2, from p.
void dualSenseLayout(const BYTE* p, State& s) {
    s.lx = axisX(p[0]);
    s.ly = axisY(p[1]);
    sonyButtons(p[7], p[8], s);
}

bool parseSony(bool dualSense, size_t reportSize, const BYTE* b, DWORD n, State& s) {
    if (n < 10) return false;
    switch (b[0]) {
        case 0x01:
            if (dualSense && reportSize == 64 && n >= 11) dualSenseLayout(b + 1, s);
            else ds4Layout(b + 1, s);
            return true;
        case 0x11:
            if (n < 12) return false;
            ds4Layout(b + 3, s);
            return true;
        case 0x31:
            if (n < 12) return false;
            dualSenseLayout(b + 2, s);
            return true;
        default:
            return false;
    }
}

bool containsI(const std::wstring& s, const wchar_t* what) {
    std::wstring low = s;
    for (auto& c : low) c = static_cast<wchar_t>(towlower(c));
    return low.find(what) != std::wstring::npos;
}

void publish(const State& s) {
    g_buttons.store(s.buttons, std::memory_order_relaxed);
    g_lx.store(s.lx, std::memory_order_relaxed);
    g_ly.store(s.ly, std::memory_order_relaxed);
    g_last.store(GetTickCount64(), std::memory_order_relaxed);
}

// Reads one connected PlayStation pad forever. Returns when it goes away.
void runPad() {
    for (;;) {
        GUID hid;
        HidD_GetHidGuid(&hid);
        HDEVINFO set = SetupDiGetClassDevsW(&hid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (set == INVALID_HANDLE_VALUE) return;
        HANDLE handle = INVALID_HANDLE_VALUE;
        bool dualSense = false;
        DWORD reportSize = 128;

        SP_DEVICE_INTERFACE_DATA ifd{};
        ifd.cbSize = sizeof(ifd);
        for (DWORD i = 0; SetupDiEnumDeviceInterfaces(set, nullptr, &hid, i, &ifd); ++i) {
            DWORD need = 0;
            SetupDiGetDeviceInterfaceDetailW(set, &ifd, nullptr, 0, &need, nullptr);
            if (!need) continue;
            std::vector<BYTE> mem(need);
            auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data());
            detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
            if (!SetupDiGetDeviceInterfaceDetailW(set, &ifd, detail, need, nullptr, nullptr)) continue;
            std::wstring path = detail->DevicePath;

            HANDLE probe = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (probe == INVALID_HANDLE_VALUE) continue;
            HIDD_ATTRIBUTES at{};
            at.Size = sizeof(at);
            bool sony = HidD_GetAttributes(probe, &at) && at.VendorID == 0x054C;
            bool padCollection = false;
            PHIDP_PREPARSED_DATA pp = nullptr;
            HIDP_CAPS caps{};
            if (sony && HidD_GetPreparsedData(probe, &pp)) {
                if (HidP_GetCaps(pp, &caps) == HIDP_STATUS_SUCCESS) {
                    padCollection = caps.UsagePage == 0x01 && (caps.Usage == 0x05 || caps.Usage == 0x04);
                    reportSize = caps.InputReportByteLength ? caps.InputReportByteLength : 128;
                }
                HidD_FreePreparsedData(pp);
            }
            wchar_t product[128] = {};
            if (sony && padCollection) HidD_GetProductString(probe, product, sizeof(product));
            CloseHandle(probe);
            if (!sony || !padCollection) continue;
            const std::wstring prod(product);
            dualSense = at.ProductID == 0x0CE6 || at.ProductID == 0x0DF2 || containsI(prod, L"dualsense");
            // Prefer the main gamepad collection (usage 5) over joystick collections.
            if (caps.Usage != 0x05) continue;

            handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                                 FILE_FLAG_OVERLAPPED, nullptr);
            if (handle == INVALID_HANDLE_VALUE) continue;
            break;
        }
        SetupDiDestroyDeviceInfoList(set);

        if (handle == INVALID_HANDLE_VALUE) {
            Sleep(1000);
            continue;
        }

        std::vector<BYTE> buf(reportSize ? reportSize : 128, 0);
        HANDLE ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        while (handle != INVALID_HANDLE_VALUE) {
            ResetEvent(ev);
            OVERLAPPED ov{};
            ov.hEvent = ev;
            DWORD got = 0;
            BOOL ok = ReadFile(handle, buf.data(), DWORD(buf.size()), nullptr, &ov);
            if (!ok && GetLastError() == ERROR_IO_PENDING) {
                const DWORD w = WaitForSingleObject(ev, 500);
                if (w != WAIT_OBJECT_0) {
                    CancelIoEx(handle, &ov);
                    continue;
                }
                if (!GetOverlappedResult(handle, &ov, &got, FALSE)) break;
            } else if (!ok) {
                break;
            } else {
                got = DWORD(buf.size());
            }
            State s{};
            if (parseSony(dualSense, buf.size(), buf.data(), got, s)) publish(s);
        }
        if (ev) CloseHandle(ev);
        if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
        Sleep(500);
    }
}

DWORD WINAPI threadMain(LPVOID) {
    runPad();
    return 0;
}

}  // namespace

void start() {
    static bool started = false;
    if (started) return;
    started = true;
    HANDLE t = CreateThread(nullptr, 0, threadMain, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
}

bool read(VhPad* out) {
    const ULONGLONG last = g_last.load(std::memory_order_relaxed);
    if (!out || last == 0 || GetTickCount64() - last > 1500) return false;
    *out = VhPad{};
    out->buttons = g_buttons.load(std::memory_order_relaxed);
    out->thumbLX = static_cast<SHORT>(g_lx.load(std::memory_order_relaxed));
    out->thumbLY = static_cast<SHORT>(g_ly.load(std::memory_order_relaxed));
    return true;
}

}  // namespace padhid
