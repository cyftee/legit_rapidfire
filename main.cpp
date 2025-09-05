#include <windows.h>
#include "resource.h"
#include <string>
#include <vector>
#include <random>

HINSTANCE hInst;
HWND hIntervalEdit, hHotkeyCombo, hToggleButton, hRandomCheckbox;
bool isClicking = false;
bool randomize = false;
UINT_PTR clickTimer = 0;
int intervalMs = 50;
UINT userHotkey = VK_F6;

std::vector<std::pair<std::wstring, UINT>> hotkeys = {
    {L"F1", VK_F1}, {L"F2", VK_F2}, {L"F3", VK_F3}, {L"F4", VK_F4},
    {L"F5", VK_F5}, {L"F6", VK_F6}, {L"F7", VK_F7}, {L"F8", VK_F8},
    {L"F9", VK_F9}, {L"F10", VK_F10}, {L"F11", VK_F11}, {L"F12", VK_F12}
};

int GetRandomizedInterval(int baseMs) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(-2, 2);
    return max(1, baseMs + dist(gen));
}

bool IsMouse1Down() {
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
}

void SimulateClick() {
    INPUT input[2] = {};
    input[0].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].type = INPUT_MOUSE;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    SendInput(2, input, sizeof(INPUT));
}

void StartClicking(HWND hwnd) {
    SetTimer(hwnd, ID_TIMER_CLICK, intervalMs, NULL);
    SetWindowText(hToggleButton, L"Вимкнути");
    isClicking = true;
}

void StopClicking(HWND hwnd) {
    KillTimer(hwnd, ID_TIMER_CLICK);
    SetWindowText(hToggleButton, L"Увімкнути");
    isClicking = false;
}


INT_PTR CALLBACK MainDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_INITDIALOG:
        hIntervalEdit = GetDlgItem(hwnd, IDC_INTERVAL_EDIT);
        hHotkeyCombo = GetDlgItem(hwnd, IDC_HOTKEY_COMBO);
        hToggleButton = GetDlgItem(hwnd, IDC_TOGGLE_BUTTON);
        hRandomCheckbox = GetDlgItem(hwnd, IDC_RANDOM_CHECKBOX);

        SetWindowText(hIntervalEdit, L"50");

        for (auto& hk : hotkeys)
            SendMessage(hHotkeyCombo, CB_ADDSTRING, 0, (LPARAM)hk.first.c_str());

        SendMessage(hHotkeyCombo, CB_SETCURSEL, 5, 0); // Default F6
        userHotkey = hotkeys[5].second;
        RegisterHotKey(hwnd, 1, 0, userHotkey);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_HOTKEY_COMBO:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                int sel = static_cast<int>(SendMessage(hHotkeyCombo, CB_GETCURSEL, 0, 0));
                userHotkey = (sel == CB_ERR) ? VK_F6 : hotkeys[sel].second;
                UnregisterHotKey(hwnd, 1);
                RegisterHotKey(hwnd, 1, 0, userHotkey);
            }
            break;

        case IDC_TOGGLE_BUTTON:
            wchar_t buf[16];
            GetWindowText(hIntervalEdit, buf, 16);
            intervalMs = _wtoi(buf);
            if (intervalMs < 1) intervalMs = 1;

            randomize = (SendMessage(hRandomCheckbox, BM_GETCHECK, 0, 0) == BST_CHECKED);

            isClicking ? StopClicking(hwnd) : StartClicking(hwnd);
            break;
        }
        break;

    case WM_TIMER:
        if (wParam == ID_TIMER_CLICK && IsMouse1Down()) {
            SimulateClick();
            int nextInterval = randomize ? GetRandomizedInterval(intervalMs) : intervalMs;
            KillTimer(hwnd, ID_TIMER_CLICK);
            SetTimer(hwnd, ID_TIMER_CLICK, nextInterval, NULL);
        }
        break;

    case WM_HOTKEY:
        if (wParam == 1) {
            isClicking ? StopClicking(hwnd) : StartClicking(hwnd);
        }
        break;

    case WM_CLOSE:
        UnregisterHotKey(hwnd, 1);
        EndDialog(hwnd, 0);
        break;
    }
    return FALSE;
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int) {
    hInst = hInstance;
    DialogBox(hInstance, MAKEINTRESOURCE(IDD_MAIN_DIALOG), NULL, MainDlgProc);
    return 0;
}