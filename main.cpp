#include "game_state.h"
#include "assets.h"
#include "world.h"
#include "renderer.h"
#include <mmsystem.h>
#include <chrono>
#include <algorithm>
#include <cstring>
#include <thread>
#include <fstream>

int screenWidth = 1280;
int screenHeight = 720;
GameState gameState = STATE_TITLE;

int titleMenuIndex = 0;
int optionsMenuIndex = 0;
int resIndex = 0;
const int resWidths[2]  = { 1280, 854 };
const int resHeights[2] = { 720,  480 };

int refreshIndex = 0;
const int refreshRates[4] = { 60, 75, 90, 120 };
bool displayModeChanged = false;

int fpsLimitIndex = 3;
const int fpsLimits[4] = { 60, 90, 120, 0 };

int fovIndex = 1; // Default 90 degrees (plane scale 0.90)
const int fovDegrees[4] = { 75, 90, 105, 120 };
const double fovPlaneScales[4] = { 0.72, 0.90, 1.12, 1.40 };
double configSavedTimer = 0.0;

bool running = true;
bool keys[256] = {};
bool showMinimap = true;
int currentLevel = 1;
int currentFPS = 60;
double titlePulseTimer = 0.0;
POINT lastMouseClient = { 0, 0 };

vector<uint32_t> pixelBuffer;
vector<double> zBuffer;
BITMAPINFO bitmapInfo = {};

void SaveConfig() {
    ofstream out("config.cfg");
    if (!out.is_open()) return;
    out << resIndex << "\n"
        << refreshIndex << "\n"
        << fpsLimitIndex << "\n"
        << fovIndex << "\n";
}

void LoadConfig() {
    ifstream in("config.cfg");
    if (!in.is_open()) return;
    int r = 0, hz = 0, fps = 3, fov = 1;
    if (in >> r >> hz >> fps >> fov) {
        resIndex = clamp(r, 0, 1);
        refreshIndex = clamp(hz, 0, 3);
        fpsLimitIndex = clamp(fps, 0, 3);
        fovIndex = clamp(fov, 0, 3);
    }
}

void ApplyResolution(int idx) {
    resIndex = clamp(idx, 0, 1);
    screenWidth = resWidths[resIndex];
    screenHeight = resHeights[resIndex];

    pixelBuffer.assign(screenWidth * screenHeight, 0x00000000);
    zBuffer.assign(screenWidth, 0.0);

    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = screenWidth;
    bitmapInfo.bmiHeader.biHeight = -screenHeight;
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;
}

void ApplyRefreshRate(int idx) {
    refreshIndex = clamp(idx, 0, 3);
    int targetHz = refreshRates[refreshIndex];

    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm)) {
        dm.dmDisplayFrequency = targetHz;
        dm.dmFields = DM_DISPLAYFREQUENCY;
        if (ChangeDisplaySettingsW(&dm, CDS_FULLSCREEN) == DISP_CHANGE_SUCCESSFUL) {
            displayModeChanged = true;
        }
    }
}

void StartGameFromTitle(HWND hwnd) {
    memset(keys, 0, sizeof(keys));
    isScoped = false;
    zoomFactor = 1.0;
    PlaySfx(sndPickup);
    gameState = STATE_PLAYING;
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);
    ShowCursor(FALSE);
}

void ActivateTitleMenuSelection(HWND hwnd) {
    if (titleMenuIndex == 0) {
        StartGameFromTitle(hwnd);
    } else if (titleMenuIndex == 1) {
        PlaySfx(sndPickup);
        optionsMenuIndex = 0;
        configSavedTimer = 0.0;
        gameState = STATE_OPTIONS;
    } else if (titleMenuIndex == 2) {
        SaveConfig();
        running = false;
        PostQuitMessage(0);
    }
}

void AdjustOptionSelection(int dir) {
    PlaySfx(sndPickup);
    if (optionsMenuIndex == 0) {
        resIndex = (resIndex + dir + 2) % 2;
        ApplyResolution(resIndex);
        SaveConfig();
    } else if (optionsMenuIndex == 1) {
        refreshIndex = (refreshIndex + dir + 4) % 4;
        ApplyRefreshRate(refreshIndex);
        SaveConfig();
    } else if (optionsMenuIndex == 2) {
        fpsLimitIndex = (fpsLimitIndex + dir + 4) % 4;
        SaveConfig();
    } else if (optionsMenuIndex == 3) {
        fovIndex = (fovIndex + dir + 4) % 4;
        SaveConfig();
    } else if (optionsMenuIndex == 4) {
        SaveConfig();
        configSavedTimer = 2.0;
    } else if (optionsMenuIndex == 5) {
        SaveConfig();
        gameState = STATE_TITLE;
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_DESTROY || uMsg == WM_CLOSE) {
        SaveConfig();
        running = false;
        PostQuitMessage(0);
        return 0;
    }

    if (uMsg == WM_KILLFOCUS || uMsg == WM_CAPTURECHANGED) {
        memset(keys, 0, sizeof(keys));
        return 0;
    }

    if (uMsg == WM_MOUSEMOVE) {
        RECT cr;
        GetClientRect(hwnd, &cr);
        if (cr.right > 0 && cr.bottom > 0) {
            int mx = (LOWORD(lParam) * screenWidth) / cr.right;
            int my = (HIWORD(lParam) * screenHeight) / cr.bottom;
            lastMouseClient = { mx, my };

            if (gameState == STATE_TITLE) {
                int boxW = (screenWidth * 360) / 1280;
                int boxH = (screenHeight * 54) / 720;
                int boxX = (screenWidth - boxW) / 2;
                int startY = (screenHeight * 370) / 720;
                int stepY  = (screenHeight * 72) / 720;
                for (int i = 0; i < 3; i++) {
                    int by = startY + i * stepY;
                    if (mx >= boxX && mx <= boxX + boxW && my >= by && my <= by + boxH) {
                        titleMenuIndex = i;
                    }
                }
            } else if (gameState == STATE_OPTIONS) {
                int optW = (screenWidth * 660) / 1280;
                int optX = (screenWidth - optW) / 2;
                int boxH = (screenHeight * 46) / 720;
                int startY = (screenHeight * 200) / 720;
                int stepY  = (screenHeight * 58) / 720;
                for (int i = 0; i < 6; i++) {
                    int by = startY + i * stepY;
                    if (mx >= optX && mx <= optX + optW && my >= by && my <= by + boxH) {
                        optionsMenuIndex = i;
                    }
                }
            }
        }
        return 0;
    }

    if (uMsg == WM_KEYDOWN && wParam < 256) {
        bool wasDown = keys[wParam];
        keys[wParam] = true;

        if (gameState == STATE_TITLE) {
            if (!wasDown) {
                if (wParam == VK_UP || wParam == 'W') {
                    titleMenuIndex = (titleMenuIndex + 2) % 3;
                    PlaySfx(sndPickup);
                } else if (wParam == VK_DOWN || wParam == 'S') {
                    titleMenuIndex = (titleMenuIndex + 1) % 3;
                    PlaySfx(sndPickup);
                } else if (wParam == VK_RETURN || wParam == VK_SPACE) {
                    ActivateTitleMenuSelection(hwnd);
                } else if (wParam == VK_ESCAPE) {
                    SaveConfig();
                    running = false;
                    PostQuitMessage(0);
                }
            }
            return 0;
        }

        if (gameState == STATE_OPTIONS) {
            if (!wasDown) {
                if (wParam == VK_UP || wParam == 'W') {
                    optionsMenuIndex = (optionsMenuIndex + 5) % 6;
                    PlaySfx(sndPickup);
                } else if (wParam == VK_DOWN || wParam == 'S') {
                    optionsMenuIndex = (optionsMenuIndex + 1) % 6;
                    PlaySfx(sndPickup);
                } else if (wParam == VK_LEFT || wParam == 'A') {
                    if (optionsMenuIndex < 4) AdjustOptionSelection(-1);
                } else if (wParam == VK_RIGHT || wParam == 'D' || wParam == VK_RETURN || wParam == VK_SPACE) {
                    AdjustOptionSelection(1);
                } else if (wParam == VK_ESCAPE) {
                    SaveConfig();
                    PlaySfx(sndPickup);
                    gameState = STATE_TITLE;
                }
            }
            return 0;
        }

        if (wParam == VK_ESCAPE && !wasDown) {
            memset(keys, 0, sizeof(keys));
            isScoped = false;
            gameState = STATE_TITLE;
            ShowCursor(TRUE);
            return 0;
        }

        if (wParam == 'P' && !wasDown) {
            memset(keys, 0, sizeof(keys));
            isScoped = false;
            if (gameState == STATE_PLAYING) {
                gameState = STATE_PAUSED;
                ShowCursor(TRUE);
            } else if (gameState == STATE_PAUSED) {
                gameState = STATE_PLAYING;
                ShowCursor(FALSE);
            }
            return 0;
        }

        if (gameState != STATE_PLAYING) return 0;

        if (wParam == 'R' && !wasDown && playerHealth <= 0) { RespawnGame(); return 0; }
        if (wParam == '1') currentWeapon = 1;
        if (wParam == '2') currentWeapon = 2;
        if (wParam == '3') currentWeapon = 3;
        if (wParam == 'Z' && !wasDown && playerHealth > 0) {
            isScoped = !isScoped;
            PlaySfx(sndPickup);
        }
        if (wParam == 'E' && !wasDown) InteractAhead();
        if (wParam == VK_TAB && !wasDown) showMinimap = !showMinimap;
        if (wParam == VK_SPACE && !wasDown) FireWeapon();
        return 0;
    }

    if (uMsg == WM_KEYUP && wParam < 256) {
        keys[wParam] = false;
        return 0;
    }

    if (uMsg == WM_RBUTTONDOWN && gameState == STATE_PLAYING && playerHealth > 0) {
        isScoped = !isScoped;
        PlaySfx(sndPickup);
        return 0;
    }

    if (uMsg == WM_LBUTTONDOWN) {
        if (gameState == STATE_TITLE) {
            RECT cr; GetClientRect(hwnd, &cr);
            int mx = (LOWORD(lParam) * screenWidth) / max(1L, cr.right);
            int my = (HIWORD(lParam) * screenHeight) / max(1L, cr.bottom);
            int boxW = (screenWidth * 360) / 1280;
            int boxH = (screenHeight * 54) / 720;
            int boxX = (screenWidth - boxW) / 2;
            int startY = (screenHeight * 370) / 720;
            int stepY  = (screenHeight * 72) / 720;
            for (int i = 0; i < 3; i++) {
                int by = startY + i * stepY;
                if (mx >= boxX && mx <= boxX + boxW && my >= by && my <= by + boxH) {
                    titleMenuIndex = i;
                    ActivateTitleMenuSelection(hwnd);
                    return 0;
                }
            }
            return 0;
        }

        if (gameState == STATE_OPTIONS) {
            RECT cr; GetClientRect(hwnd, &cr);
            int mx = (LOWORD(lParam) * screenWidth) / max(1L, cr.right);
            int my = (HIWORD(lParam) * screenHeight) / max(1L, cr.bottom);
            int optW = (screenWidth * 660) / 1280;
            int optX = (screenWidth - optW) / 2;
            int boxH = (screenHeight * 46) / 720;
            int startY = (screenHeight * 200) / 720;
            int stepY  = (screenHeight * 58) / 720;
            for (int i = 0; i < 6; i++) {
                int by = startY + i * stepY;
                if (mx >= optX && mx <= optX + optW && my >= by && my <= by + boxH) {
                    optionsMenuIndex = i;
                    AdjustOptionSelection(1);
                    return 0;
                }
            }
            return 0;
        }

        if (gameState == STATE_PAUSED) {
            memset(keys, 0, sizeof(keys));
            gameState = STATE_PLAYING;
            ShowCursor(FALSE);
            return 0;
        }

        keys[VK_LBUTTON] = true;
        if (playerHealth <= 0) RespawnGame();
        else FireWeapon();
        return 0;
    }

    if (uMsg == WM_LBUTTONUP) {
        keys[VK_LBUTTON] = false;
        return 0;
    }

    if (uMsg == WM_MOUSEWHEEL && gameState == STATE_PLAYING) {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        if (delta > 0) currentWeapon = (currentWeapon % 3) + 1;
        else currentWeapon = (currentWeapon == 1) ? 3 : (currentWeapon - 1);
        return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int main() {
    SetProcessDPIAware();
    timeBeginPeriod(1);

    LoadConfig();
    ApplyResolution(resIndex);
    if (refreshIndex > 0) ApplyRefreshRate(refreshIndex);
    GenerateTextures();
    GenerateSounds();
    LoadExternalAssets();
    LoadLevel(1);

    const wchar_t CLASS_NAME[] = L"DoomEngineWindow";
    HINSTANCE hInstance = GetModuleHandle(NULL);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    int fullW = GetSystemMetrics(SM_CXSCREEN);
    int fullH = GetSystemMetrics(SM_CYSCREEN);

    HWND hwnd = CreateWindowExW(
        WS_EX_APPWINDOW, CLASS_NAME, L"DOOM",
        WS_POPUP | WS_VISIBLE,
        0, 0, fullW, fullH,
        NULL, NULL, hInstance, NULL
    );
    ShowWindow(hwnd, SW_SHOWMAXIMIZED);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    HDC hdc = GetDC(hwnd);
    MSG msg = {};
    auto lastTime = chrono::high_resolution_clock::now();
    double fpsAccum = 0.0;
    int fpsFrames = 0;

    while (running) {
        auto frameStart = chrono::high_resolution_clock::now();

        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        double dt = chrono::duration<double>(frameStart - lastTime).count();
        lastTime = frameStart;
        if (dt <= 0.0) dt = 0.001;
        if (dt > 0.1)  dt = 0.1;

        fpsAccum += dt;
        fpsFrames++;
        if (fpsAccum >= 0.5) {
            currentFPS = int(fpsFrames / fpsAccum);
            fpsAccum = 0.0;
            fpsFrames = 0;
        }

        UpdateGame(dt, hwnd);
        RenderFrame();

        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        StretchDIBits(
            hdc,
            0, 0, clientRect.right, clientRect.bottom,
            0, 0, screenWidth, screenHeight,
            pixelBuffer.data(), &bitmapInfo,
            DIB_RGB_COLORS, SRCCOPY
        );

        int targetFps = fpsLimits[fpsLimitIndex];
        if (targetFps > 0) {
            double targetFrameTime = 1.0 / double(targetFps);
            while (true) {
                auto now = chrono::high_resolution_clock::now();
                double elapsed = chrono::duration<double>(now - frameStart).count();
                if (elapsed >= targetFrameTime) break;
                if (targetFrameTime - elapsed > 0.002) {
                    this_thread::sleep_for(chrono::milliseconds(1));
                }
            }
        }
    }

    SaveConfig();
    if (displayModeChanged) {
        ChangeDisplaySettingsW(NULL, 0);
    }
    timeEndPeriod(1);
    ShowCursor(TRUE);
    ReleaseDC(hwnd, hdc);
    return 0;
}