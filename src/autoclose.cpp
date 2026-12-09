
#include "backend.h"

#include <windows.h>
#include <fstream>
#include <map>
#include <thread>
#include <vector>

namespace backend {

extern std::wstring g_exeDir;

std::atomic<bool> autoCloseMinEnabled{ false };

static std::atomic<bool> g_acThreadStarted{ false };

static std::wstring AutoCloseMinFilePath() { return g_exeDir + L"\\autoclose.dat"; }

static void AutoCloseMinThread() {
    std::map<HWND, int> minTicks;
    for (;;) {
        Sleep(1000);
        if (!autoCloseMinEnabled) { if (!minTicks.empty()) minTicks.clear(); continue; }
        std::map<HWND, int> next;
        for (HWND h : RobloxWindowHandles()) {
            if (!IsWindow(h) || !IsIconic(h)) continue;
            int ticks = (minTicks.count(h) ? minTicks[h] : 0) + 1;
            if (ticks >= 3) {
                PostMessageW(h, WM_CLOSE, 0, 0);
                Log("[v] Auto-closed a Roblox client that was left minimised.");
            } else {
                next[h] = ticks;
            }
        }
        minTicks.swap(next);
    }
}

void LoadAutoCloseMinSettings() {
    std::ifstream f(AutoCloseMinFilePath().c_str());
    int on = 0;
    if (f >> on) autoCloseMinEnabled = on != 0;
    if (!g_acThreadStarted.exchange(true)) std::thread(AutoCloseMinThread).detach();
}

void SetAutoCloseMinEnabled(bool on) {
    autoCloseMinEnabled = on;
    std::ofstream f(AutoCloseMinFilePath().c_str(), std::ios::trunc);
    if (f) f << (on ? 1 : 0);
}

}
