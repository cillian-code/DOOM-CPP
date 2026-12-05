#include "renderer.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <omp.h>

// Precomputed 32-level distance shading lookup table [shade 0..31][channel 0..255]
static uint8_t shadeLUT[32][256];
static bool shadeLUTInitialized = false;

static void InitShadeLUT() {
    if (shadeLUTInitialized) return;
    for (int level = 0; level < 32; level++) {
        double factor = double(level) / 31.0;
        for (int c = 0; c < 256; c++) {
            shadeLUT[level][c] = uint8_t(c * factor);
        }
    }
    shadeLUTInitialized = true;
}

static inline uint32_t FastShade(uint32_t color, int lightIdx) {
    const uint8_t* lut = shadeLUT[lightIdx];
    return (uint32_t(lut[(color >> 16) & 0xFF]) << 16) |
           (uint32_t(lut[(color >> 8)  & 0xFF]) << 8)  |
            uint32_t(lut[ color        & 0xFF]);
}

static inline int DistToLightIdx(double distSq) {
    int idx = int((31.0 / (1.0 + distSq * 0.06)) + 0.5);
    return clamp(idx, 0, 31);
}

static void DrawCharBitmap(char ch, int startX, int startY, int scale, uint32_t color) {
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    uint8_t rows[7] = {0,0,0,0,0,0,0};
    switch (ch) {
        case '0': { uint8_t g[7]={0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}; memcpy(rows,g,7); break; }
        case '1': { uint8_t g[7]={0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}; memcpy(rows,g,7); break; }
        case '2': { uint8_t g[7]={0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}; memcpy(rows,g,7); break; }
        case '3': { uint8_t g[7]={0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}; memcpy(rows,g,7); break; }
        case '4': { uint8_t g[7]={0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}; memcpy(rows,g,7); break; }
        case '5': { uint8_t g[7]={0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}; memcpy(rows,g,7); break; }
        case '6': { uint8_t g[7]={0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
        case '7': { uint8_t g[7]={0x1F,0x01,0x02,0x04,0x08,0x08,0x08}; memcpy(rows,g,7); break; }
        case '8': { uint8_t g[7]={0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
        case '9': { uint8_t g[7]={0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}; memcpy(rows,g,7); break; }
        case 'A': { uint8_t g[7]={0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}; memcpy(rows,g,7); break; }
        case 'B': { uint8_t g[7]={0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}; memcpy(rows,g,7); break; }
        case 'C': { uint8_t g[7]={0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}; memcpy(rows,g,7); break; }
        case 'D': { uint8_t g[7]={0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}; memcpy(rows,g,7); break; }
        case 'E': { uint8_t g[7]={0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}; memcpy(rows,g,7); break; }
        case 'F': { uint8_t g[7]={0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}; memcpy(rows,g,7); break; }
        case 'G': { uint8_t g[7]={0x0E,0x11,0x10,0x17,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
        case 'H': { uint8_t g[7]={0x11,0x11,0x11,0x1F,0x11,0x11,0x11}; memcpy(rows,g,7); break; }
        case 'I': { uint8_t g[7]={0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}; memcpy(rows,g,7); break; }
        case 'K': { uint8_t g[7]={0x11,0x12,0x14,0x18,0x14,0x12,0x11}; memcpy(rows,g,7); break; }
        case 'L': { uint8_t g[7]={0x10,0x10,0x10,0x10,0x10,0x10,0x1F}; memcpy(rows,g,7); break; }
        case 'M': { uint8_t g[7]={0x11,0x1B,0x15,0x15,0x11,0x11,0x11}; memcpy(rows,g,7); break; }
        case 'N': { uint8_t g[7]={0x11,0x19,0x15,0x13,0x11,0x11,0x11}; memcpy(rows,g,7); break; }
        case 'O': { uint8_t g[7]={0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
        case 'P': { uint8_t g[7]={0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}; memcpy(rows,g,7); break; }
        case 'Q': { uint8_t g[7]={0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}; memcpy(rows,g,7); break; }
        case 'R': { uint8_t g[7]={0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}; memcpy(rows,g,7); break; }
        case 'S': { uint8_t g[7]={0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}; memcpy(rows,g,7); break; }
        case 'T': { uint8_t g[7]={0x1F,0x04,0x04,0x04,0x04,0x04,0x04}; memcpy(rows,g,7); break; }
        case 'U': { uint8_t g[7]={0x11,0x11,0x11,0x11,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
        case 'V': { uint8_t g[7]={0x11,0x11,0x11,0x11,0x11,0x0A,0x04}; memcpy(rows,g,7); break; }
        case 'W': { uint8_t g[7]={0x11,0x11,0x11,0x15,0x15,0x1B,0x11}; memcpy(rows,g,7); break; }
        case 'X': { uint8_t g[7]={0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}; memcpy(rows,g,7); break; }
        case 'Y': { uint8_t g[7]={0x11,0x11,0x0A,0x04,0x04,0x04,0x04}; memcpy(rows,g,7); break; }
        case 'Z': { uint8_t g[7]={0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}; memcpy(rows,g,7); break; }
        case ':': { uint8_t g[7]={0x00,0x04,0x04,0x00,0x04,0x04,0x00}; memcpy(rows,g,7); break; }
        case '<': { uint8_t g[7]={0x02,0x04,0x08,0x10,0x08,0x04,0x02}; memcpy(rows,g,7); break; }
        case '>': { uint8_t g[7]={0x08,0x04,0x02,0x01,0x02,0x04,0x08}; memcpy(rows,g,7); break; }
        case '-': { uint8_t g[7]={0x00,0x00,0x00,0x1F,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
        case '(': { uint8_t g[7]={0x02,0x04,0x08,0x08,0x08,0x04,0x02}; memcpy(rows,g,7); break; }
        case ')': { uint8_t g[7]={0x08,0x04,0x02,0x02,0x02,0x04,0x08}; memcpy(rows,g,7); break; }
        default: return;
    }

    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 5; col++) {
            if (rows[row] & (1 << (4 - col))) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        int px = startX + col * scale + sx;
                        int py = startY + row * scale + sy;
                        if (px >= 0 && px < screenWidth && py >= 0 && py < screenHeight)
                            pixelBuffer[py * screenWidth + px] = color;
                    }
                }
            }
        }
    }
}

static void DrawTextBitmap(const char* text, int startX, int startY, int scale, uint32_t color) {
    int x = startX;
    for (int i = 0; text[i] != '\0'; i++) {
        DrawCharBitmap(text[i], x, startY, scale, color);
        x += 6 * scale;
    }
}

static void DrawTextCentered(const char* text, int centerX, int startY, int scale, uint32_t color) {
    int len = int(strlen(text));
    int width = max(0, len * 6 * scale - scale);
    DrawTextBitmap(text, centerX - width / 2, startY, scale, color);
}

static void DrawHudNumber(int value, int rightX, int startY, int scale, uint32_t color) {
    value = max(0, value);
    int x = rightX;
    do {
        DrawCharBitmap(char('0' + (value % 10)), x, startY, scale, color);
        value /= 10;
        x -= (6 * scale);
    } while (value > 0);
}

static void DrawMenuButton(int x, int y, int w, int h, const char* label, bool selected, int textScale) {
    uint32_t bgCol     = selected ? 0x004A1812 : 0x001C1E24;
    uint32_t borderCol = selected ? 0x00FFAA22 : 0x00585E68;
    uint32_t textCol   = selected ? 0x00FFFF66 : 0x00CCCCCC;

    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= screenHeight) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= screenWidth) continue;
            bool isBorder = (py < y + 3 || py >= y + h - 3 || px < x + 3 || px >= x + w - 3);
            pixelBuffer[py * screenWidth + px] = isBorder ? borderCol : bgCol;
        }
    }
    int textY = y + (h - 7 * textScale) / 2;
    DrawTextCentered(label, x + w / 2, textY, textScale, textCol);
}

static void DrawFireBackground() {
    #pragma omp parallel for schedule(static)
    for (int y = 0; y < screenHeight; y++) {
        uint32_t* rowPtr = &pixelBuffer[y * screenWidth];
        int baseY = (y * 230) / screenHeight - 95;
        for (int x = 0; x < screenWidth; x++) {
            int wave = int(sin(x * 0.02 + titlePulseTimer) * 22.0);
            int intensity = clamp(baseY + wave, 0, 255);
            rowPtr[x] = (clamp(intensity + 30, 0, 255) << 16) |
                        (clamp(intensity / 3, 0, 255) << 8) |
                        clamp(intensity / 8, 0, 255);
        }
    }
}

static void DrawTitleScreen() {
    DrawFireBackground();

    static const char* logo[7] = {
        "####    ###    ###   #   #",
        "#   #  #   #  #   #  ## ##",
        "#   #  #   #  #   #  # # #",
        "#   #  #   #  #   #  #   #",
        "#   #  #   #  #   #  #   #",
        "#   #  #   #  #   #  #   #",
        "####    ###    ###   #   #"
    };
    int block = max(12, (screenWidth * 24) / 1280);
    int startX = (screenWidth - 26 * block) / 2;
    int startY = (screenHeight * 115) / 720;
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 26; c++) {
            if (logo[r][c] == '#') {
                uint32_t letterCol = (r < 3) ? 0x00FFCC22 : ((r < 5) ? 0x00E84818 : 0x00981810);
                for (int sy = 0; sy < block - 2; sy++) {
                    for (int sx = 0; sx < block - 2; sx++) {
                        int px = startX + c * block + sx;
                        int py = startY + r * block + sy;
                        if (px >= 0 && px < screenWidth && py >= 0 && py < screenHeight)
                            pixelBuffer[py * screenWidth + px] = (sx >= block - 4 || sy >= block - 4) ? 0x00220804 : letterCol;
                    }
                }
            }
        }
    }

    int boxW = (screenWidth * 360) / 1280;
    int boxH = (screenHeight * 54) / 720;
    int boxX = (screenWidth - boxW) / 2;
    int btnStartY = (screenHeight * 370) / 720;
    int stepY     = (screenHeight * 72) / 720;
    int textScale = max(2, (screenHeight * 3) / 720);

    const char* labels[3] = { "START", "OPTIONS", "QUIT" };
    for (int i = 0; i < 3; i++) {
        DrawMenuButton(boxX, btnStartY + i * stepY, boxW, boxH, labels[i], titleMenuIndex == i, textScale);
    }
}

static void DrawOptionsScreen() {
    DrawFireBackground();

    int titleScale = max(3, (screenHeight * 5) / 720);
    DrawTextCentered("OPTIONS", screenWidth / 2, (screenHeight * 95) / 720, titleScale, 0x00FFCC22);

    int optW = (screenWidth * 660) / 1280;
    int optX = (screenWidth - optW) / 2;
    int boxH = (screenHeight * 46) / 720;
    int startY = (screenHeight * 200) / 720;
    int stepY  = (screenHeight * 58) / 720;
    int textScale = max(2, (screenHeight * 3) / 720);

    char resBuf[64];
    snprintf(resBuf, sizeof(resBuf), "RESOLUTION: < %s >", (resIndex == 0) ? "720P (1280X720)" : "480P (854X480)");

    char hzBuf[64];
    snprintf(hzBuf, sizeof(hzBuf), "REFRESH RATE: < %dHZ >", refreshRates[refreshIndex]);

    char fpsBuf[64];
    if (fpsLimitIndex == 3) snprintf(fpsBuf, sizeof(fpsBuf), "LIMIT FPS: < UNLIMITED >");
    else snprintf(fpsBuf, sizeof(fpsBuf), "LIMIT FPS: < %d FPS >", fpsLimits[fpsLimitIndex]);

    char fovBuf[64];
    snprintf(fovBuf, sizeof(fovBuf), "FIELD OF VIEW (FOV): < %d DEG >", fovDegrees[fovIndex]);

    const char* rows[6] = { resBuf, hzBuf, fpsBuf, fovBuf, "SAVE OPTIONS", "BACK TO MENU" };
    for (int i = 0; i < 6; i++) {
        DrawMenuButton(optX, startY + i * stepY, optW, boxH, rows[i], optionsMenuIndex == i, textScale);
    }

    int hintScale = max(1, (screenHeight * 2) / 720);
    if (configSavedTimer > 0.0) {
        DrawTextCentered("CONFIGURATION SAVED TO CONFIG.CFG", screenWidth / 2, (screenHeight * 565) / 720, hintScale, 0x0038FF58);
    }
    DrawTextCentered("USE ARROWS OR CLICK TO CHANGE - AUTO SAVES CONFIG", screenWidth / 2, (screenHeight * 605) / 720, hintScale, 0x00CCCCCC);
}

static void DrawMinimap() {
    if (!showMinimap) return;
    int baseScale = (mapWidth > 16) ? 6 : 9;
    int scale = max(4, (screenHeight * baseScale) / 720);
    int offX = (screenWidth * 16) / 1280;
    int offY = (screenHeight * 16) / 720;

    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {
            uint32_t col = 0x00101418;
            if (worldMap[y][x] == 5) col = (doorOpenAmount[y][x] > 0.5) ? 0x00226633 : 0x00DD4422;
            else if (worldMap[y][x] == 6) col = 0x0020FF50;
            else if (worldMap[y][x] > 0) col = 0x00486858;

            for (int py = 0; py < scale; py++)
                for (int px = 0; px < scale; px++)
                    pixelBuffer[(offY + y * scale + py) * screenWidth + (offX + x * scale + px)] = col;
        }
    }

    for (const auto& b : barrels) {
        if (!b.intact) continue;
        int bx = offX + int(b.x * scale);
        int by = offY + int(b.y * scale);
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++)
                pixelBuffer[(by + dy) * screenWidth + (bx + dx)] = 0x0020E020;
    }
    for (const auto& p : pickups) {
        if (!p.active) continue;
        int px = offX + int(p.x * scale);
        int py = offY + int(p.y * scale);
        uint32_t pCol = (p.type == 0) ? 0x0033FF88 : 0x00FFDD33;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++)
                pixelBuffer[(py + dy) * screenWidth + (px + dx)] = pCol;
    }
    for (const auto& e : enemies) {
        if (!e.alive) continue;
        int ex = offX + int(e.x * scale);
        int ey = offY + int(e.y * scale);
        uint32_t eCol = (e.type == 2) ? 0x00FF8800 : ((e.type == 1) ? 0x00FF20AA : 0x00FF2222);
        int rad = (e.type == 2) ? 3 : 2;
        for (int dy = -rad; dy <= rad; dy++)
            for (int dx = -rad; dx <= rad; dx++)
                pixelBuffer[(ey + dy) * screenWidth + (ex + dx)] = eCol;
    }

    int plX = offX + int(posX * scale);
    int plY = offY + int(posY * scale);
    int rayLen = max(8, (screenHeight * 14) / 720);
    for (int i = 0; i < rayLen; i++)
        pixelBuffer[(plY + int(dirY * i)) * screenWidth + (plX + int(dirX * i))] = 0x0000FF00;
}

static void DrawWeaponAndHUD() {
    int hudHeight = (screenHeight * 64) / 720;
    int viewHeight = screenHeight - hudHeight;
    double uiScale = double(screenHeight) / 720.0;

// Scope Overlay when zoomed in (Right-Click or Z)
    if (zoomFactor > 1.05) {
        int cx = screenWidth / 2;
        int cy = viewHeight / 2;
        double scopeRad = (viewHeight * 0.44) / ((zoomFactor - 1.0) / 1.35 + 0.15);
        int rInner = int(viewHeight * 0.42);
        int rOuter = rInner + max(3, int(5 * uiScale));

        #pragma omp parallel for schedule(static)
        for (int y = 0; y < viewHeight; y++) {
            uint32_t* row = &pixelBuffer[y * screenWidth];
            int dy = y - cy;
            for (int x = 0; x < screenWidth; x++) {
                int dx = x - cx;
                int distSq = dx * dx + dy * dy;
                if (distSq > rOuter * rOuter) {
                    row[x] = FastShade(row[x], 4); // Darkened scope vignette
                } else if (distSq >= rInner * rInner) {
                    row[x] = 0x0028E8FF; // Cyan scope ring
                } else if (abs(dx) <= 1 || abs(dy) <= 1) {
                    if (abs(dx) > 6 || abs(dy) > 6) {
                        row[x] = 0x00FF2828; // Precision red crosshairs
                    }
                }
            }
        }
        DrawTextCentered("SCOPE 2.3X [RMB / Z]", cx, int(18 * uiScale), max(1, int(2 * uiScale)), 0x0028E8FF);
    }

    int cx = screenWidth / 2;
    int cy = viewHeight / 2;
    int chSize = max(4, int(8 * uiScale));
    int chGap  = max(1, int(2 * uiScale));
    for (int i = -chSize; i <= chSize; i++) {
        if (abs(i) > chGap) {
            pixelBuffer[cy * screenWidth + (cx + i)] = 0x0000FF00;
            pixelBuffer[(cy + i) * screenWidth + cx] = 0x0000FF00;
        }
    }

    int bobX = int(cos(weaponBobTimer) * 9.0 * uiScale);
    int bobY = int(abs(sin(weaponBobTimer)) * 9.0 * uiScale);
    double maxCd = (currentWeapon == 1) ? 0.45 : ((currentWeapon == 2) ? 0.09 : 0.16);
    int recoilY = int((shootCooldown / maxCd) * (currentWeapon == 1 ? 26.0 : 12.0) * uiScale);

    int gunCenterX = screenWidth / 2 + bobX;
    int gunBottomY = viewHeight + bobY + recoilY;

    if (muzzleFlashTimer > 0.0) {
        int flashY = gunBottomY - int((currentWeapon == 1 ? 175 : 145) * uiScale);
        int rad = int((currentWeapon == 1 ? 36 : 24) * uiScale);
        uint32_t coreCol = (currentWeapon == 3) ? 0x00FFFFFF : 0x00FFFFCC;
        uint32_t edgeCol = (currentWeapon == 3) ? 0x0028E8FF : 0x00FF9911;
        for (int dy = -rad; dy <= rad / 2; dy++) {
            for (int dx = -rad - int(10 * uiScale); dx <= rad + int(10 * uiScale); dx++) {
                double r = hypot(dx * 0.8, dy);
                if (r < rad && ((dx + dy) % 2 == 0 || r < rad * 0.6)) {
                    int px = gunCenterX + dx;
                    int py = flashY + dy;
                    if (px >= 0 && px < screenWidth && py >= 0 && py < viewHeight)
                        pixelBuffer[py * screenWidth + px] = (r < rad * 0.45) ? coreCol : edgeCol;
                }
            }
        }
    }

    if (currentWeapon == 1) {
        int gunH = int(158 * uiScale);
        int midY = int(-98 * uiScale);
        for (int y = -gunH; y < 0; y++) {
            int py = gunBottomY + y;
            if (py < 0 || py >= viewHeight) continue;
            int halfWidth = (y < midY) ? int(15 * uiScale) : int((21 + (y - midY) / (4.0 * uiScale)) * uiScale);
            for (int x = -halfWidth; x <= halfWidth; x++) {
                int px = gunCenterX + x;
                if (px < 0 || px >= screenWidth) continue;
                uint32_t col = 0x002B2E34;
                if (y < midY) {
                    int bx = int(abs(x) / uiScale);
                    if (bx >= 6 && bx <= 8) col = 0x006E7682;
                    else if (bx <= 1) col = 0x00141619;
                } else {
                    col = ((int(y / uiScale) / 6) % 2 == 0) ? 0x005C381E : 0x00472A14;
                    if (abs(x) <= int(4 * uiScale)) col = 0x00363A42;
                }
                pixelBuffer[py * screenWidth + px] = col;
            }
        }
    } else if (currentWeapon == 2) {
        int gunH = int(132 * uiScale);
        int midY = int(-68 * uiScale);
        for (int y = -gunH; y < 0; y++) {
            int py = gunBottomY + y;
            if (py < 0 || py >= viewHeight) continue;
            int halfWidth = (y < midY) ? int(24 * uiScale) : int(34 * uiScale);
            for (int x = -halfWidth; x <= halfWidth; x++) {
                int px = gunCenterX + x;
                if (px < 0 || px >= screenWidth) continue;
                uint32_t col = 0x00343840;
                if (y < midY) {
                    int barrelShift = (chaingunSpinFrame % 2) * 4;
                    int sx = int(x / uiScale);
                    int sy = int(y / uiScale);
                    if (abs((sx + barrelShift) % 10) <= 2) col = 0x008892A0;
                    else col = 0x00181A1E;
                    if ((sy >= -108 && sy <= -105) || (sy >= -82 && sy <= -79)) col = 0x00D4A017;
                } else {
                    col = (abs(x) > int(24 * uiScale)) ? 0x0022252A : 0x00484E58;
                }
                pixelBuffer[py * screenWidth + px] = col;
            }
        }
    } else {
        int gunH = int(142 * uiScale);
        int midY = int(-82 * uiScale);
        for (int y = -gunH; y < 0; y++) {
            int py = gunBottomY + y;
            if (py < 0 || py >= viewHeight) continue;
            int halfWidth = (y < midY) ? int(20 * uiScale) : int(30 * uiScale);
            for (int x = -halfWidth; x <= halfWidth; x++) {
                int px = gunCenterX + x;
                if (px < 0 || px >= screenWidth) continue;
                uint32_t col = 0x003B424E;
                if (y < midY && abs(x) <= int(8 * uiScale) && ((int(y / uiScale) / 8) % 2 == 0)) col = 0x0028E8FF;
                else if (abs(x) >= halfWidth - max(2, int(3 * uiScale))) col = 0x0020242A;
                pixelBuffer[py * screenWidth + px] = col;
            }
        }
    }

    int panelW = screenWidth / 4;
    for (int y = viewHeight; y < screenHeight; y++) {
        for (int x = 0; x < screenWidth; x++) {
            bool border = (y <= viewHeight + 1 || y >= screenHeight - 2 || (x % panelW) <= 1);
            pixelBuffer[y * screenWidth + x] = border ? 0x00686868 : 0x002B2D32;
        }
    }

    int numScale = max(3, int(5 * uiScale));
    int numY = viewHeight + (hudHeight - 7 * numScale) / 2;
    DrawHudNumber(playerHealth, (screenWidth * 230) / 1280, numY, numScale, (playerHealth > 30) ? 0x00E02828 : 0x00FF2020);
    DrawHudNumber(playerAmmo,   (screenWidth * 550) / 1280, numY, numScale, (currentWeapon == 3) ? 0x0028E8FF : 0x00F0B828);
    DrawHudNumber(currentLevel, (screenWidth * 840) / 1280, numY, numScale, 0x0040D8FF);
    DrawHudNumber(killCount,   (screenWidth * 1105) / 1280, numY, numScale, 0x0038E058);

    // Bottom-Right Character Mugshot Box
    int faceSize = hudHeight - max(6, int(8 * uiScale));
    int faceX = screenWidth - faceSize - max(4, int(6 * uiScale));
    int faceY = viewHeight + (hudHeight - faceSize) / 2;

    int eyeShift = int(sin(weaponBobTimer * 0.45) * 2.0);
    if (damageFlashTimer > 0.0) eyeShift = 0;

    for (int fy = 0; fy < faceSize; fy++) {
        int py = faceY + fy;
        if (py < 0 || py >= screenHeight) continue;
        int texY = (fy * TEX_SIZE) / faceSize;

        for (int fx = 0; fx < faceSize; fx++) {
            int px = faceX + fx;
            if (px < 0 || px >= screenWidth) continue;

            if (fx < 2 || fy < 2) {
                pixelBuffer[py * screenWidth + px] = 0x00181A1E;
                continue;
            }
            if (fx >= faceSize - 2 || fy >= faceSize - 2) {
                pixelBuffer[py * screenWidth + px] = 0x00888E98;
                continue;
            }

            int texX = (fx * TEX_SIZE) / faceSize;
            if (texY >= 27 && texY <= 30 && abs(texX - 32) >= 4 && abs(texX - 32) <= 10) {
                texX = clamp(texX + eyeShift, 0, TEX_SIZE - 1);
            }

            uint32_t col = faceSprite[texY * TEX_SIZE + texX];

            if ((pickupFlashTimer > 0.0 || muzzleFlashTimer > 0.0) &&
                texY >= 27 && texY <= 30 && abs(texX - 32) >= 4 && abs(texX - 32) <= 10) {
                col = 0x00FFCC22;
            }

            if (col != 0x0022242A && texY >= 18 && texY <= 53) {
                int bloodHash = (texX * 17 + texY * 31) % 100;
                if ((playerHealth < 70 && texY >= 38 && bloodHash < 18) ||
                    (playerHealth < 35 && bloodHash < 32)) {
                    col = 0x00AA1414;
                }
            }

            if (damageFlashTimer > 0.0) {
                int r = min(255, int(((col >> 16) & 0xFF) + 85));
                int g = int(((col >> 8) & 0xFF) * 0.6);
                int b = int((col & 0xFF) * 0.6);
                col = (r << 16) | (g << 8) | b;
            }

            pixelBuffer[py * screenWidth + px] = col;
        }
    }

    int fpsScale = max(2, int(3 * uiScale));
    DrawHudNumber(currentFPS, screenWidth - int(36 * uiScale), int(18 * uiScale), fpsScale, 0x0038FF58);

    // Parallel post-process screen flashes
    int viewPixels = screenWidth * viewHeight;
    if (pickupFlashTimer > 0.0) {
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < viewPixels; i++) {
            uint32_t c = pixelBuffer[i];
            pixelBuffer[i] = (min(255, int(((c >> 16) & 0xFF) + 35)) << 16) |
                             (min(255, int(((c >> 8) & 0xFF) + 30)) << 8) | (c & 0xFF);
        }
    }
    if (explosionFlashTimer > 0.0) {
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < viewPixels; i++) {
            uint32_t c = pixelBuffer[i];
            pixelBuffer[i] = (min(255, int(((c >> 16) & 0xFF) + 85)) << 16) |
                             (min(255, int(((c >> 8) & 0xFF) + 55)) << 8) | (c & 0xFF);
        }
    }
    if (damageFlashTimer > 0.0) {
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < viewPixels; i++) {
            uint32_t c = pixelBuffer[i];
            pixelBuffer[i] = (min(255, int(((c >> 16) & 0xFF) + 90)) << 16) | (c & 0x0000FFFF);
        }
    }
    if (playerHealth <= 0) {
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < viewPixels; i++) {
            uint32_t c = pixelBuffer[i];
            int r = min(255, int(((c >> 16) & 0xFF) * 0.5 + 110));
            int g = int(((c >> 8) & 0xFF) * 0.15);
            int b = int((c & 0xFF) * 0.15);
            pixelBuffer[i] = (r << 16) | (g << 8) | b;
        }
        DrawTextCentered("YOU DIED - PRESS R TO RESPAWN", screenWidth / 2, viewHeight / 2 - 20, max(2, int(4 * uiScale)), 0x00FFFFFF);
    }

    DrawMinimap();
}

static void RenderSpriteBillboard(double sx, double sy, const vector<uint32_t>& spriteTex, bool hitFlash, bool fullBright, int viewHeight, int halfH, double invDet) {
    double spriteX = sx - posX;
    double spriteY = sy - posY;

    double transformX = invDet * (dirY * spriteX - dirX * spriteY);
    double transformY = invDet * (-planeY * spriteX + planeX * spriteY);
    if (transformY <= 0.1) return;

    int spriteScreenX = int((screenWidth / 2.0) * (1.0 + transformX / transformY));
    int spriteHeight = abs(int(viewHeight / transformY));
    int spriteWidth  = spriteHeight;

    int drawStartY = max(0, -spriteHeight / 2 + halfH);
    int drawEndY   = min(viewHeight - 1, spriteHeight / 2 + halfH);
    int drawStartX = max(0, -spriteWidth / 2 + spriteScreenX);
    int drawEndX   = min(screenWidth - 1, spriteWidth / 2 + spriteScreenX);

    int lightIdx = fullBright ? 31 : DistToLightIdx(transformY * transformY);
    const uint32_t* texPtr = spriteTex.data();

    for (int stripe = drawStartX; stripe <= drawEndX; stripe++) {
        if (transformY >= zBuffer[stripe]) continue;

        int texX = int(256 * (stripe - (-spriteWidth / 2 + spriteScreenX)) * TEX_SIZE / spriteWidth) / 256;
        if (texX < 0 || texX >= TEX_SIZE) continue;

        for (int y = drawStartY; y <= drawEndY; y++) {
            int d = y * 256 - viewHeight * 128 + spriteHeight * 128;
            int texY = ((d * TEX_SIZE) / spriteHeight) / 256;
            if (texY < 0 || texY >= TEX_SIZE) continue;

            uint32_t color = texPtr[texY * TEX_SIZE + texX];
            if (color != TRANSPARENT_COLOR)
                pixelBuffer[y * screenWidth + stripe] = hitFlash ? 0x00FF5555 : FastShade(color, lightIdx);
        }
    }
}

void RenderFrame() {
    InitShadeLUT();

    if (gameState == STATE_TITLE) { DrawTitleScreen(); return; }
    if (gameState == STATE_OPTIONS) { DrawOptionsScreen(); return; }

    int hudHeight = (screenHeight * 64) / 720;
    int viewHeight = screenHeight - hudHeight;
    int halfH = viewHeight / 2;

    // 1. Parallel Fixed-Point Floor & Ceiling Scanlines
    double rayDirX0 = dirX - planeX;
    double rayDirY0 = dirY - planeY;
    double deltaRayX = (2.0 * planeX) / double(screenWidth);
    double deltaRayY = (2.0 * planeY) / double(screenWidth);

    const uint32_t* floorTex = textures[7].data();
    const uint32_t* ceilTex  = textures[8].data();

    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = halfH + 1; y < viewHeight; y++) {
        int p = y - halfH;
        double rowDistance = (0.5 * viewHeight) / double(p);

        int32_t floorStepX = int32_t(rowDistance * deltaRayX * 65536.0);
        int32_t floorStepY = int32_t(rowDistance * deltaRayY * 65536.0);
        int32_t fx = int32_t((posX + rowDistance * rayDirX0) * 65536.0);
        int32_t fy = int32_t((posY + rowDistance * rayDirY0) * 65536.0);

        double distSq = rowDistance * rowDistance;
        int floorLight = DistToLightIdx(distSq);
        int ceilLight  = max(0, (floorLight * 217) >> 8); // ~0.85 brightness

        int ceilY = viewHeight - y - 1;
        uint32_t* floorRow = &pixelBuffer[y * screenWidth];
        uint32_t* ceilRow  = (ceilY >= 0 && ceilY < halfH) ? &pixelBuffer[ceilY * screenWidth] : nullptr;

        for (int x = 0; x < screenWidth; x++) {
            int tx = (fx >> 16) & (TEX_SIZE - 1);
            int ty = (fy >> 16) & (TEX_SIZE - 1);
            fx += floorStepX;
            fy += floorStepY;

            int texIdx = (ty << 6) | tx;
            floorRow[x] = FastShade(floorTex[texIdx], floorLight);
            if (ceilRow) ceilRow[x] = FastShade(ceilTex[texIdx], ceilLight);
        }
    }

    uint32_t* horizonRow = &pixelBuffer[halfH * screenWidth];
    for (int x = 0; x < screenWidth; x++) horizonRow[x] = 0x00101216;

    // 2. Parallel Wall, Door & Switch Raycasting Columns
    #pragma omp parallel for schedule(dynamic, 16)
    for (int x = 0; x < screenWidth; x++) {
        double cameraX = 2.0 * x / double(screenWidth) - 1.0;
        double rayDirX = dirX + planeX * cameraX;
        double rayDirY = dirY + planeY * cameraX;

        int mapX = int(posX);
        int mapY = int(posY);

        double deltaDistX = (rayDirX == 0) ? 1e30 : abs(1.0 / rayDirX);
        double deltaDistY = (rayDirY == 0) ? 1e30 : abs(1.0 / rayDirY);

        double sideDistX, sideDistY;
        int stepX, stepY;

        if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
        else             { stepX =  1; sideDistX = (mapX + 1.0 - posX) * deltaDistX; }
        if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
        else             { stepY =  1; sideDistY = (mapY + 1.0 - posY) * deltaDistY; }

        int hit = 0, side = 0;
        double perpWallDist = 0.0, wallX = 0.0;

        while (hit == 0) {
            if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
            else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }

            int tile = worldMap[mapY][mapX];
            if (tile == 5) {
                double dist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
                double wx = (side == 0) ? (posY + dist * rayDirY) : (posX + dist * rayDirX);
                wx -= floor(wx);
                if (wx >= doorOpenAmount[mapY][mapX]) {
                    hit = 1;
                    perpWallDist = dist;
                    wallX = wx - doorOpenAmount[mapY][mapX];
                }
            } else if (tile > 0) {
                hit = 1;
                perpWallDist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
                wallX = (side == 0) ? (posY + perpWallDist * rayDirY) : (posX + perpWallDist * rayDirX);
                wallX -= floor(wallX);
            }
        }

        if (perpWallDist < 0.05) perpWallDist = 0.05;
        zBuffer[x] = perpWallDist;

        int lineHeight = int(viewHeight / perpWallDist);
        int drawStart = max(0, -lineHeight / 2 + halfH);
        int drawEnd   = min(viewHeight - 1, lineHeight / 2 + halfH);

        int texX = int(wallX * double(TEX_SIZE));
        if (worldMap[mapY][mapX] != 5) {
            if (side == 0 && rayDirX > 0) texX = TEX_SIZE - texX - 1;
            if (side == 1 && rayDirY < 0) texX = TEX_SIZE - texX - 1;
        }
        texX = clamp(texX, 0, TEX_SIZE - 1);

        int texNum = clamp(worldMap[mapY][mapX], 1, 6);
        int lightIdx = DistToLightIdx(perpWallDist * perpWallDist);
        if (side == 1 && texNum != 6) lightIdx = (lightIdx * 184) >> 8; // ~0.72 side shadow

        const uint32_t* wallTex = textures[texNum].data();
        double step = 1.0 * TEX_SIZE / lineHeight;
        double texPos = (drawStart - halfH + lineHeight / 2) * step;

        for (int y = drawStart; y <= drawEnd; y++) {
            int texY = int(texPos) & (TEX_SIZE - 1);
            texPos += step;
            uint32_t color = wallTex[(texY << 6) | texX];
            pixelBuffer[y * screenWidth + x] = FastShade(color, lightIdx);
        }
    }

    // 3. Zero-Allocation Sprite Sorting & Billboard Rendering
    struct RenderItem {
        double x, y, dist;
        int kind;
        int index;
    };
    static vector<RenderItem> items;
    items.clear();

    for (int i = 0; i < (int)enemies.size(); i++)
        if (enemies[i].alive) items.push_back({ enemies[i].x, enemies[i].y, hypot(posX - enemies[i].x, posY - enemies[i].y), 0, i });
    for (int i = 0; i < (int)pickups.size(); i++)
        if (pickups[i].active) items.push_back({ pickups[i].x, pickups[i].y, hypot(posX - pickups[i].x, posY - pickups[i].y), 1, i });
    for (int i = 0; i < (int)projectiles.size(); i++)
        if (projectiles[i].active) items.push_back({ projectiles[i].x, projectiles[i].y, hypot(posX - projectiles[i].x, posY - projectiles[i].y), 2, i });
    for (int i = 0; i < (int)barrels.size(); i++)
        if (barrels[i].intact) items.push_back({ barrels[i].x, barrels[i].y, hypot(posX - barrels[i].x, posY - barrels[i].y), 3, i });

    sort(items.begin(), items.end(), [](const RenderItem& a, const RenderItem& b) {
        return a.dist > b.dist;
    });

    double invDet = 1.0 / (planeX * dirY - dirX * planeY);
    for (const auto& item : items) {
        if (item.kind == 0) {
            const auto& e = enemies[item.index];
            const auto& tex = (e.type == 1) ? cacoSprite : impSprite;
            RenderSpriteBillboard(item.x, item.y, tex, e.hitFlashTimer > 0.0, false, viewHeight, halfH, invDet);
        } else if (item.kind == 1) {
            const auto& tex = (pickups[item.index].type == 0) ? medkitSprite : ammoSprite;
            RenderSpriteBillboard(item.x, item.y, tex, false, false, viewHeight, halfH, invDet);
        } else if (item.kind == 2) {
            const auto& tex = projectiles[item.index].fromPlayer ? plasmaBoltSprite : fireballSprite;
            RenderSpriteBillboard(item.x, item.y, tex, false, true, viewHeight, halfH, invDet);
        } else {
            RenderSpriteBillboard(item.x, item.y, barrelSprite, false, false, viewHeight, halfH, invDet);
        }
    if (item.kind == 0) {
            const auto& e = enemies[item.index];
            const auto& tex = (e.type == 2) ? cyberSprite : ((e.type == 1) ? cacoSprite : impSprite);
            RenderSpriteBillboard(item.x, item.y, tex, e.hitFlashTimer > 0.0, false, viewHeight, halfH, invDet);
        }
    }

    // 4. Weapon, HUD & Radar
    DrawWeaponAndHUD();

    if (gameState == STATE_PAUSED) {
        int viewPixels = screenWidth * viewHeight;
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < viewPixels; i++) {
            pixelBuffer[i] = FastShade(pixelBuffer[i], 14);
        }
        DrawTextCentered("PAUSED - PRESS P TO RESUME", screenWidth / 2, viewHeight / 2 - 20, max(2, (screenHeight * 4) / 720), 0x00FFCC22);
    }

}