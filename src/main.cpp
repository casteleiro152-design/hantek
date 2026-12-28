#define UNICODE
#define _UNICODE
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")

static HWND g_edit = nullptr;

std::wstring GetProperty(HDEVINFO set, SP_DEVINFO_DATA& data, DWORD property) {
    DWORD type = 0, needed = 0;
    SetupDiGetDeviceRegistryPropertyW(set, &data, property, &type, nullptr, 0, &needed);
    if (!needed) return L"";
    std::vector<BYTE> buffer(needed + sizeof(wchar_t), 0);
    if (!SetupDiGetDeviceRegistryPropertyW(set, &data, property, &type,
        buffer.data(), static_cast<DWORD>(buffer.size()), nullptr)) return L"";
    if (type == REG_MULTI_SZ) {
        std::wstring result;
        const wchar_t* p = reinterpret_cast<const wchar_t*>(buffer.data());
        while (*p) {
            if (!result.empty()) result += L"; ";
            result += p;
            p += wcslen(p) + 1;
        }
        return result;
    }
    return reinterpret_cast<const wchar_t*>(buffer.data());
}

std::wstring GetInstanceId(HDEVINFO set, SP_DEVINFO_DATA& data) {
    DWORD needed = 0;
    SetupDiGetDeviceInstanceIdW(set, &data, nullptr, 0, &needed);
    if (!needed) return L"";
    std::vector<wchar_t> buffer(needed + 1, 0);
    if (!SetupDiGetDeviceInstanceIdW(set, &data, buffer.data(),
        static_cast<DWORD>(buffer.size()), nullptr)) return L"";
    return buffer.data();
}

std::wstring ToUpper(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return towupper(c); });
    return s;
}

std::wstring ScanDevices() {
    std::wstringstream out;
    out << L"HANTEK SCOPE - USB DEVICE CHECK\r\n";
    out << L"----------------------------------------\r\n";
    out << L"This tool only detects Windows device entries. It does not read waveforms.\r\n";
    out << L"It does not change or replace any driver.\r\n\r\n";

    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr,
        DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE) {
        out << L"ERROR: Windows SetupAPI could not enumerate devices.\r\n";
        return out.str();
    }

    int found = 0;
    int usbCount = 0;
    for (DWORD i = 0;; ++i) {
        SP_DEVINFO_DATA data{};
        data.cbSize = sizeof(data);
        if (!SetupDiEnumDeviceInfo(set, i, &data)) {
            if (GetLastError() == ERROR_NO_MORE_ITEMS) break;
            continue;
        }

        const auto enumerator = GetProperty(set, data, SPDRP_ENUMERATOR_NAME);
        const auto description = GetProperty(set, data, SPDRP_DEVICEDESC);
        const auto friendly = GetProperty(set, data, SPDRP_FRIENDLYNAME);
        const auto manufacturer = GetProperty(set, data, SPDRP_MFG);
        const auto hardware = GetProperty(set, data, SPDRP_HARDWAREID);
        const auto instance = GetInstanceId(set, data);

        const std::wstring all = ToUpper(enumerator + L" " + description + L" " +
            friendly + L" " + manufacturer + L" " + hardware + L" " + instance);

        const bool isUsb = ToUpper(enumerator) == L"USB" ||
                           ToUpper(instance).find(L"USB\\") == 0;
        const bool isHantek = all.find(L"HANTEK") != std::wstring::npos ||
                              all.find(L"1008C") != std::wstring::npos;

        if (isUsb) ++usbCount;
        if (isHantek) {
            ++found;
            out << L"[POSSIBLE HANTEK DEVICE]\r\n";
            out << L"Name: " << (friendly.empty() ? description : friendly) << L"\r\n";
            out << L"Manufacturer: " << manufacturer << L"\r\n";
            out << L"Enumerator: " << enumerator << L"\r\n";
            out << L"Hardware IDs: " << hardware << L"\r\n";
            out << L"Instance ID: " << instance << L"\r\n\r\n";
        }
    }
    SetupDiDestroyDeviceInfoList(set);

    out << L"USB device entries found: " << usbCount << L"\r\n";
    out << L"Possible Hantek matches: " << found << L"\r\n\r\n";
    if (!found) {
        out << L"No device entry containing Hantek/1008C was found.\r\n";
        out << L"That does NOT prove the device is unsupported. The driver may use a generic name.\r\n";
        out << L"Keep the original Hantek driver installed. Do not use Zadig or replace drivers yet.\r\n";
    } else {
        out << L"Copy the Hardware IDs and Instance ID and share them for the next integration step.\r\n";
    }
    return out.str();
}

void Refresh() {
    const std::wstring result = ScanDevices();
    SetWindowTextW(g_edit, result.c_str());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowW(L"BUTTON", L"Refresh USB devices", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            12, 12, 180, 32, hwnd, reinterpret_cast<HMENU>(1), nullptr, nullptr);
        g_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY |
            WS_VSCROLL | WS_HSCROLL,
            12, 56, 760, 430, hwnd, nullptr, nullptr, nullptr);
        SendMessageW(g_edit, WM_SETFONT,
            reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);
        Refresh();
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == 1) Refresh();
        return 0;
    case WM_SIZE:
        if (g_edit) MoveWindow(g_edit, 12, 56, LOWORD(lp) - 24,
            HIWORD(lp) - 68, TRUE);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    const wchar_t CLASS_NAME[] = L"HantekScopeDeviceCheck";
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"HantekScope - Device Check (Stage 1)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 810, 550,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
