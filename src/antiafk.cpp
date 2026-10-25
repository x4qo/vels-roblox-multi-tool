
#include "backend.h"

#include <windows.h>
#include <algorithm>
#include <ctime>
#include <fstream>
#include <thread>

namespace backend {

extern std::wstring g_exeDir;

std::atomic<bool> antiAfkEnabled{ false };
std::atomic<long long> antiAfkNextAt{ 0 };
std::atomic<long long> antiAfkLastAt{ 0 };
std::atomic<int> antiAfkLastClicked{ 0 };
std::atomic<int> antiAfkLastTotal{ 0 };

static const int kPeriodSeconds = 18 * 60;
static const int kFirstPassSeconds = 60;
static const int kRetrySeconds = 30;

static std::atomic<bool> g_threadStarted{ false };
static std::atomic<bool> g_runNow{ false };

static std::wstring AntiAfkFilePath() { return g_exeDir + L"\\antiafk.dat"; }

static DWORD UserIdleMs() {
    LASTINPUTINFO li = { sizeof(li) };
    return GetLastInputInfo(&li) ? GetTickCount() - li.dwTime : 60000;
}

static bool WaitForeground(HWND h) {
    for (int i = 0; i < 20; ++i) {
        if (GetForegroundWindow() == h) return true;
        Sleep(15);
    }
    return false;
}

static bool BringToFront(HWND h, const std::vector<HWND>& ours) {
    HWND fg = GetForegroundWindow();
    if (fg == h) return true;
    DWORD self = GetCurrentThreadId(), other = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
    bool attached = other && other != self && AttachThreadInput(self, other, TRUE);
    SetForegroundWindow(h);
    BringWindowToTop(h);
    if (attached) AttachThreadInput(self, other, FALSE);
    if (WaitForeground(h)) return true;

    SwitchToThisWindow(h, TRUE);
    if (WaitForeground(h)) return true;

    if (std::find(ours.begin(), ours.end(), GetForegroundWindow()) == ours.end()) return false;
    INPUT alt[2] = {};
    alt[0].type = alt[1].type = INPUT_KEYBOARD;
    alt[0].ki.wVk = alt[1].ki.wVk = VK_MENU;
    alt[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, alt, sizeof(INPUT));
    SetForegroundWindow(h);
    return WaitForeground(h);
}

static bool ClickWindow(HWND h, const std::vector<HWND>& ours) {
    bool wasMin = IsIconic(h) != 0;
    if (wasMin) ShowWindow(h, SW_RESTORE);
    bool ok = false;
    if (BringToFront(h, ours)) {
        Sleep(wasMin ? 350 : 120);
        RECT rc;
        if (GetClientRect(h, &rc) && rc.right > 0 && rc.bottom > 0) {
            int x = rc.right / 2, y = std::min(std::max((int)rc.bottom * 12 / 100, 60), (int)rc.bottom - 1);
            LPARAM at = MAKELPARAM(x, y);
            PostMessageW(h, WM_MOUSEMOVE, 0, at);
            int clicks = 0;
            for (int i = 0; i < 2 && GetForegroundWindow() == h; ++i) {
                PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, at);
                Sleep(45);
                PostMessageW(h, WM_LBUTTONUP, 0, at);
                Sleep(110);
                ++clicks;
            }
            ok = clicks == 2;
        }
    }
    if (wasMin) ShowWindow(h, SW_SHOWMINNOACTIVE);
    return ok;
}

static void AntiAfkPass(bool manual) {
    std::vector<HWND> wins = RobloxWindowHandles();
    int total = (int)wins.size(), clicked = 0;
    if (total) {
        HWND prev = GetForegroundWindow();
        for (HWND h : wins) {
            if (!IsWindow(h)) { --total; continue; }
            if (ClickWindow(h, wins)) ++clicked;
            Sleep(60);
        }
        if (prev && IsWindow(prev) && !IsIconic(prev) && GetForegroundWindow() != prev) BringToFront(prev, wins);
    }
    antiAfkLastAt = (long long)std::time(nullptr);
    antiAfkLastClicked = clicked;
    antiAfkLastTotal = total;

    static int retries = 0;
    bool missed = clicked < total;
    if (missed && retries < 2 && !manual) ++retries; else retries = 0;
    antiAfkNextAt = (long long)std::time(nullptr) + (missed && retries ? kRetrySeconds : kPeriodSeconds);

    if (missed && !retries)
        Log("[!] Anti-AFK reached " + std::to_string(clicked) + " of " + std::to_string(total) +
            " Roblox windows. Keep the PC unlocked.");
    else if (manual)
        Log(total ? "[v] Anti-AFK clicked " + std::to_string(clicked) + " Roblox window" + (clicked == 1 ? "" : "s") + "."
                  : std::string("[i] Anti-AFK: no Roblox windows are open."));
}

static void AntiAfkThread() {
    for (;;) {
        Sleep(1000);
        bool manual = g_runNow.exchange(false);
        if (!manual) {
            if (!antiAfkEnabled || (long long)std::time(nullptr) < antiAfkNextAt.load()) continue;
            for (int i = 0; i < 45 && UserIdleMs() < 2000 && antiAfkEnabled; ++i) Sleep(1000);
            if (!antiAfkEnabled) continue;
        }
        AntiAfkPass(manual);
    }
}

void LoadAntiAfkSettings() {
    std::ifstream f(AntiAfkFilePath().c_str());
    int on = 0;
    if (f >> on) antiAfkEnabled = on != 0;
    antiAfkNextAt = (long long)std::time(nullptr) + kFirstPassSeconds;
    if (!g_threadStarted.exchange(true)) std::thread(AntiAfkThread).detach();
}

void SetAntiAfkEnabled(bool on) {
    if (on && !antiAfkEnabled) antiAfkNextAt = (long long)std::time(nullptr) + kFirstPassSeconds;
    antiAfkEnabled = on;
    std::ofstream f(AntiAfkFilePath().c_str(), std::ios::trunc);
    if (f) f << (on ? 1 : 0);
}

void RunAntiAfkNow() { g_runNow = true; }

}
