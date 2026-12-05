#include "assets.h"
#include <mmsystem.h>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <fstream>

vector<uint32_t> textures[9];
vector<uint32_t> impSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> cacoSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> cyberSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> barrelSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> medkitSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> ammoSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> fireballSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> plasmaBoltSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);
vector<uint32_t> faceSprite(TEX_SIZE * TEX_SIZE, TRANSPARENT_COLOR);

vector<uint8_t> sndShotgun;
vector<uint8_t> sndChaingun;
vector<uint8_t> sndPlasma;
vector<uint8_t> sndExplosion;
vector<uint8_t> sndHit;
vector<uint8_t> sndPickup;
vector<uint8_t> sndDoor;
vector<uint8_t> sndFireball;

// Persistent Multi-Voice Low-Latency waveOut Mixer (8 simultaneous channels)
static const int NUM_AUDIO_VOICES = 8;
static HWAVEOUT hWaveOut[NUM_AUDIO_VOICES] = {};
static WAVEHDR waveHeaders[NUM_AUDIO_VOICES] = {};
static int nextVoice = 0;
static bool audioInitialized = false;

static void InitAudioEngine() {
    if (audioInitialized) return;

    WAVEFORMATEX wfx = {};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = 22050;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = (wfx.nChannels * wfx.wBitsPerSample) / 8;
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

    for (int i = 0; i < NUM_AUDIO_VOICES; i++) {
        waveOutOpen(&hWaveOut[i], WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL);
    }
    audioInitialized = true;
}

static vector<uint8_t> CreateWavBuffer(const vector<int16_t>& samples, int sampleRate = 22050) {
    uint32_t dataSize = uint32_t(samples.size() * sizeof(int16_t));
    uint32_t fileSize = 36 + dataSize;
    vector<uint8_t> wav(44 + dataSize);

    auto write32 = [&](int offset, uint32_t val) {
        wav[offset]     = val & 0xFF;
        wav[offset + 1] = (val >> 8) & 0xFF;
        wav[offset + 2] = (val >> 16) & 0xFF;
        wav[offset + 3] = (val >> 24) & 0xFF;
    };
    auto write16 = [&](int offset, uint16_t val) {
        wav[offset]     = val & 0xFF;
        wav[offset + 1] = (val >> 8) & 0xFF;
    };

    memcpy(&wav[0], "RIFF", 4);
    write32(4, fileSize);
    memcpy(&wav[8], "WAVEfmt ", 8);
    write32(16, 16);
    write16(20, 1);
    write16(22, 1);
    write32(24, sampleRate);
    write32(28, sampleRate * 2);
    write16(32, 2);
    write16(34, 16);
    memcpy(&wav[36], "data", 4);
    write32(40, dataSize);
    memcpy(&wav[44], samples.data(), dataSize);
    return wav;
}

void GenerateSounds() {
    InitAudioEngine();

    const int SR = 22050;
    uint32_t seed = 1337;
    auto randNoise = [&]() -> double {
        seed = seed * 1664525u + 1013904223u;
        return ((seed >> 16) / 32768.0) - 1.0;
    };

    // Shotgun (instant punchy transient at t=0)
    {
        int n = int(SR * 0.35);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = exp(-t * 11.0);
            double boom = cos(2.0 * 3.14159 * (95.0 - t * 140.0) * t);
            s[i] = int16_t(clamp((randNoise() * 0.75 + boom * 0.55) * env, -1.0, 1.0) * 26000);
        }
        sndShotgun = CreateWavBuffer(s, SR);
    }

    // Chaingun
    {
        int n = int(SR * 0.11);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = exp(-t * 24.0);
            double crack = cos(2.0 * 3.14159 * (180.0 - t * 450.0) * t);
            s[i] = int16_t(clamp((randNoise() * 0.65 + crack * 0.5) * env, -1.0, 1.0) * 22000);
        }
        sndChaingun = CreateWavBuffer(s, SR);
    }

    // Plasma Rifle
    {
        int n = int(SR * 0.20);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = exp(-t * 15.0);
            double pew = sin(2.0 * 3.14159 * (980.0 - t * 3200.0) * t);
            s[i] = int16_t(clamp((pew * 0.8 + randNoise() * 0.2) * env, -1.0, 1.0) * 21000);
        }
        sndPlasma = CreateWavBuffer(s, SR);
    }

    // Barrel Explosion
    {
        int n = int(SR * 0.55);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = exp(-t * 6.0);
            double sub = cos(2.0 * 3.14159 * (65.0 - t * 70.0) * t);
            s[i] = int16_t(clamp((randNoise() * 0.85 + sub * 0.75) * env, -1.0, 1.0) * 29000);
        }
        sndExplosion = CreateWavBuffer(s, SR);
    }

    // Hit / Grunt
    {
        int n = int(SR * 0.18);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = exp(-t * 14.0);
            double freq = 160.0 - t * 320.0;
            s[i] = int16_t(clamp((sin(2.0 * 3.14159 * freq * t) * 0.6 + randNoise() * 0.4) * env, -1.0, 1.0) * 20000);
        }
        sndHit = CreateWavBuffer(s, SR);
    }

    // Pickup / Menu Click
    {
        int n = int(SR * 0.14);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double freq = (t < 0.07) ? 520.0 : 780.0;
            double env = 1.0 - (t / 0.14);
            s[i] = int16_t(clamp(sin(2.0 * 3.14159 * freq * t) * env, -1.0, 1.0) * 18000);
        }
        sndPickup = CreateWavBuffer(s, SR);
    }

    // Door
    {
        int n = int(SR * 0.30);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = sin(3.14159 * (t / 0.30));
            s[i] = int16_t(clamp((sin(2.0 * 3.14159 * 110.0 * t) * 0.5 + randNoise() * 0.25) * env, -1.0, 1.0) * 16000);
        }
        sndDoor = CreateWavBuffer(s, SR);
    }

    // Fireball
    {
        int n = int(SR * 0.22);
        vector<int16_t> s(n);
        for (int i = 0; i < n; i++) {
            double t = double(i) / SR;
            double env = exp(-t * 9.0);
            double freq = 420.0 - t * 900.0;
            s[i] = int16_t(clamp((sin(2.0 * 3.14159 * freq * t) * 0.4 + randNoise() * 0.5) * env, -1.0, 1.0) * 17000);
        }
        sndFireball = CreateWavBuffer(s, SR);
    }
}

void PlaySfx(const vector<uint8_t>& wav) {
    if (wav.size() <= 44) return;
    if (!audioInitialized) InitAudioEngine();

    // Find a free voice first; otherwise steal the oldest voice
    int voice = -1;
    for (int i = 0; i < NUM_AUDIO_VOICES; i++) {
        int idx = (nextVoice + i) % NUM_AUDIO_VOICES;
        DWORD flags = waveHeaders[idx].dwFlags;
        if ((flags & WHDR_INQUEUE) == 0 || (flags & WHDR_DONE) != 0) {
            voice = idx;
            break;
        }
    }
    if (voice == -1) {
        voice = nextVoice;
        waveOutReset(hWaveOut[voice]);
    }
    nextVoice = (voice + 1) % NUM_AUDIO_VOICES;

    if (waveHeaders[voice].dwFlags & WHDR_PREPARED) {
        waveOutUnprepareHeader(hWaveOut[voice], &waveHeaders[voice], sizeof(WAVEHDR));
    }

    // Skip the 44-byte WAV header and stream raw PCM samples immediately
    memset(&waveHeaders[voice], 0, sizeof(WAVEHDR));
    waveHeaders[voice].lpData = reinterpret_cast<LPSTR>(const_cast<uint8_t*>(wav.data() + 44));
    waveHeaders[voice].dwBufferLength = DWORD(wav.size() - 44);

    waveOutPrepareHeader(hWaveOut[voice], &waveHeaders[voice], sizeof(WAVEHDR));
    waveOutWrite(hWaveOut[voice], &waveHeaders[voice], sizeof(WAVEHDR));
}

void GenerateTextures() {
    for (int i = 1; i <= 8; i++) textures[i].resize(TEX_SIZE * TEX_SIZE);

    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int grain = ((x * 7 + y * 13) % 25) - 12;

            bool isMortar = (y % 16 == 0) || (((x + (y / 16) * 16) % 32) == 0);
            if (isMortar) textures[1][y * TEX_SIZE + x] = 0x00555555;
            else textures[1][y * TEX_SIZE + x] = (clamp(165 + grain, 0, 255) << 16) | (clamp(42 + grain / 2, 0, 255) << 8) | clamp(42 + grain / 2, 0, 255);

            bool border = (x < 3 || x >= 61 || y < 3 || y >= 61 || x == 32 || y == 32);
            bool rivet  = ((x == 6 || x == 57) && (y == 6 || y == 57));
            if (rivet) textures[2][y * TEX_SIZE + x] = 0x0032CD32;
            else if (border) textures[2][y * TEX_SIZE + x] = 0x00303840;
            else {
                int base = clamp(95 + grain, 0, 255);
                textures[2][y * TEX_SIZE + x] = (base << 16) | ((base + 12) << 8) | (base + 18);
            }

            bool stoneSeam = (y % 32 == 0) || (((x + (y / 32) * 16) % 32) == 0);
            if (stoneSeam) textures[3][y * TEX_SIZE + x] = 0x001E283A;
            else textures[3][y * TEX_SIZE + x] = (clamp(50 + grain, 0, 255) << 16) | (clamp(85 + grain, 0, 255) << 8) | clamp(175 + grain, 0, 255);

            if (y < 12 || y >= 52) textures[4][y * TEX_SIZE + x] = 0x002B2B2B;
            else textures[4][y * TEX_SIZE + x] = (((x + y) / 8) % 2 == 0) ? 0x00D4A017 : 0x001C1C1C;

            bool doorEdge = (x < 4 || x >= 60 || y < 4 || y >= 60 || abs(x - 32) <= 1);
            bool lockStripe = (y >= 28 && y <= 35 && ((x / 4) % 2 == 0));
            if (lockStripe) textures[5][y * TEX_SIZE + x] = 0x00E04020;
            else if (doorEdge) textures[5][y * TEX_SIZE + x] = 0x0022262C;
            else {
                int base = clamp(125 + grain, 0, 255);
                textures[5][y * TEX_SIZE + x] = (base << 16) | (base << 8) | (base + 8);
            }

            bool switchBox = (x >= 20 && x <= 44 && y >= 18 && y <= 46);
            bool greenLever = (x >= 26 && x <= 38 && y >= 24 && y <= 36);
            if (greenLever) textures[6][y * TEX_SIZE + x] = 0x0020FF40;
            else if (switchBox) textures[6][y * TEX_SIZE + x] = 0x001E2228;
            else {
                int base = clamp(85 + grain, 0, 255);
                textures[6][y * TEX_SIZE + x] = (base << 16) | ((base + 10) << 8) | (base + 14);
            }

            if (x % 32 == 0 || y % 32 == 0) textures[7][y * TEX_SIZE + x] = 0x002A2520;
            else {
                int base = clamp(76 + grain, 0, 255);
                textures[7][y * TEX_SIZE + x] = (base << 16) | ((base - 8) << 8) | (base - 14);
            }

            bool rib = (x % 16 < 3) || (y % 32 == 0);
            bool ceilingLight = (x >= 26 && x <= 38 && y >= 26 && y <= 38);
            if (ceilingLight) textures[8][y * TEX_SIZE + x] = 0x009AA6B8;
            else if (rib) textures[8][y * TEX_SIZE + x] = 0x001B1E24;
            else {
                int base = clamp(46 + grain / 2, 0, 255);
                textures[8][y * TEX_SIZE + x] = (base << 16) | ((base + 4) << 8) | (base + 10);
            }

            int dx = x - 32;
            int dy = y - 32;

            uint32_t spColor = TRANSPARENT_COLOR;
            if (y >= 8 && y <= 15 && (abs(dx) >= 7 && abs(dx) <= 10) && (y - 8 >= abs(dx) - 7)) spColor = 0x00D8D0C0;
            else if (y >= 13 && y <= 24 && abs(dx) <= 8) {
                spColor = 0x007A442A;
                if (y >= 17 && y <= 18 && (abs(dx) >= 3 && abs(dx) <= 5)) spColor = 0x00FF2020;
                if (y >= 21 && y <= 22 && abs(dx) <= 4) spColor = (x % 2 == 0) ? 0x00EEE8AA : 0x00330000;
            } else if (y >= 25 && y <= 44 && abs(dx) <= 13 - (y - 25) / 5) {
                int shade = ((x * 5 + y * 9) % 20) - 10;
                spColor = (clamp(128 + shade, 0, 255) << 16) | (clamp(68 + shade / 2, 0, 255) << 8) | clamp(42 + shade / 2, 0, 255);
                if (y <= 28 && abs(dx) >= 11) spColor = 0x00E0D8C8;
            } else if (y >= 26 && y <= 43 && abs(dx) >= 12 && abs(dx) <= 17) {
                spColor = (y >= 40) ? 0x00DCDCDC : 0x006E3B23;
            } else if (y >= 45 && y <= 61 && abs(dx) >= 3 && abs(dx) <= 10) {
                spColor = (y >= 58) ? 0x003B2316 : 0x00663620;
            }
            impSprite[y * TEX_SIZE + x] = spColor;

            double cacoR = hypot(dx, dy + 4);
            if (cacoR <= 21.0) {
                int shade = ((x * 3 + y * 7) % 24) - 12;
                uint32_t cCol = (clamp(205 + shade, 0, 255) << 16) | (clamp(28 + shade / 2, 0, 255) << 8) | clamp(36 + shade / 2, 0, 255);
                if (y < 14 && (abs(dx) == 6 || abs(dx) == 13 || dx == 0)) cCol = 0x00ECE6D8;
                if (hypot(dx, dy + 11) <= 4.5) cCol = (abs(dx) <= 1) ? 0x00102010 : 0x0028FF48;
                if (y >= 29 && y <= 41 && abs(dx) <= 14 - abs(y - 35)) {
                    cCol = 0x001E2B78;
                    if ((y == 30 || y == 40) && (x % 3 == 0)) cCol = 0x00F4F4EE;
                }
                cacoSprite[y * TEX_SIZE + x] = cCol;
            }

            // Procedural Cyberdemon Boss Sprite (64x64)
            uint32_t cyCol = TRANSPARENT_COLOR;
            int adx = abs(dx);
            int shade = ((x * 5 + y * 7) % 20) - 10;
            uint32_t skin = (clamp(172 + shade, 0, 255) << 16) |
                            (clamp(124 + shade, 0, 255) << 8)  |
                             clamp(88  + shade, 0, 255);
            uint32_t metal = (clamp(135 + shade, 0, 255) << 16) |
                             (clamp(140 + shade, 0, 255) << 8)  |
                              clamp(148 + shade, 0, 255);

            // Curved dark horns + glowing red sockets
            if (y >= 4 && y <= 11 && adx >= 7 && adx <= 18) {
                int curveY = 4 + (adx - 7) / 3;
                if (y >= curveY && y <= curveY + 3) {
                    cyCol = ((x + y) % 3 == 0) ? 0x00242428 : 0x004E5058;
                }
            }
            // Minotaur head, red eyes & snarling teeth
            if (y >= 4 && y <= 14 && adx <= 7) {
                cyCol = skin;
                if (y >= 7 && y <= 8 && (adx == 4 || adx == 5)) cyCol = 0x00FF1818;
                if (y >= 11 && y <= 12 && adx <= 4) cyCol = (x % 2 == 0) ? 0x00F0EAE0 : 0x00581010;
            }
            // Broad muscular shoulders & chest
            if (y >= 14 && y <= 27 && adx <= 14) {
                cyCol = skin;
                if (dx == 0 && y >= 16 && y <= 26) cyCol = 0x006E462C; // Chest cleft
                if (y == 22 && adx >= 3 && adx <= 10) cyCol = 0x007A4E32; // Pecs
            }
            // Exposed bloody cybernetic midsection
            if (y >= 28 && y <= 33 && adx <= 11) {
                cyCol = ((x + y) % 2 == 0) ? 0x00A81212 : 0x00380808;
            }
            // Left arm (viewer's left, dx < 0) with red hydraulic wires & claw
            if (y >= 16 && y <= 36 && dx >= -20 && dx <= -13) {
                cyCol = (y >= 32) ? 0x00C8A030 : skin;
            }
            if (y >= 18 && y <= 28 && dx >= -23 && dx <= -20 && ((x + y) % 2 == 0)) {
                cyCol = 0x00D81818; // Exposed red tubes
            }
            // Right arm (viewer's right, dx > 0) with heavy steel rocket launcher
            if (y >= 16 && y <= 27 && dx >= 13 && dx <= 20) {
                cyCol = skin;
            }
            if (y >= 26 && y <= 41 && dx >= 12 && dx <= 22) {
                cyCol = (dx == 17 || y == 34) ? 0x00484C54 : metal;
                if (y == 40 && (dx == 15 || dx == 19)) cyCol = 0x00FF2020; // Rocket muzzle glow
            }
            // Pelvis & thighs
            if (y >= 34 && y <= 45 && adx <= 12) {
                if (adx >= 2 || y <= 39) cyCol = skin;
            }
            // Mechanical cyber-leg (viewer's left, dx < 0)
            if (y >= 46 && y <= 59 && dx >= -13 && dx <= -4) {
                cyCol = (y >= 54 || dx == -9) ? 0x00585E68 : metal;
                if (y >= 47 && y <= 52 && dx == -8) cyCol = 0x00B81818; // Hydraulic core
            }
            // Hooved flesh leg (viewer's right, dx > 0)
            if (y >= 46 && y <= 61 && dx >= 3 && dx <= 12) {
                cyCol = (y >= 58) ? 0x0038281C : skin;
            }
            cyberSprite[y * TEX_SIZE + x] = cyCol;

            if (y >= 30 && y <= 61 && abs(dx) <= 10) {
                bool rim = (y == 30 || y == 40 || y == 51 || y == 61);
                bool sludgeTop = (y >= 31 && y <= 33 && abs(dx) <= 8);
                if (sludgeTop) barrelSprite[y * TEX_SIZE + x] = 0x0038FF28;
                else if (rim) barrelSprite[y * TEX_SIZE + x] = 0x00263226;
                else {
                    int bShade = clamp(95 + grain - abs(dx) * 3, 25, 160);
                    barrelSprite[y * TEX_SIZE + x] = (24 << 16) | (bShade << 8) | 28;
                }
            }

            if (y >= 42 && y <= 60 && abs(dx) <= 12) {
                bool cross = (abs(dx) <= 2 && y >= 46 && y <= 56) || (y >= 50 && y <= 52 && abs(dx) <= 6);
                bool boxBorder = (y == 42 || y == 60 || abs(dx) == 12);
                if (cross) medkitSprite[y * TEX_SIZE + x] = 0x00CC1818;
                else if (boxBorder) medkitSprite[y * TEX_SIZE + x] = 0x00889098;
                else medkitSprite[y * TEX_SIZE + x] = 0x00E8ECEF;
            }

            if (y >= 46 && y <= 60 && abs(dx) <= 10) {
                bool boxBorder = (y == 46 || y == 60 || abs(dx) == 10);
                bool shellStripe = (y >= 49 && y <= 53);
                if (boxBorder) ammoSprite[y * TEX_SIZE + x] = 0x004A1414;
                else if (shellStripe) ammoSprite[y * TEX_SIZE + x] = 0x00E8B820;
                else ammoSprite[y * TEX_SIZE + x] = 0x00B82424;
            }

            double distCenter = hypot(dx, dy);
            if (distCenter <= 11.0) {
                if (distCenter <= 4.5) fireballSprite[y * TEX_SIZE + x] = 0x00FFFFCC;
                else if (distCenter <= 8.0) fireballSprite[y * TEX_SIZE + x] = 0x00FF8811;
                else if (((x + y) % 2) == 0) fireballSprite[y * TEX_SIZE + x] = 0x00CC2200;

                if (distCenter <= 4.5) plasmaBoltSprite[y * TEX_SIZE + x] = 0x00FFFFFF;
                else if (distCenter <= 8.5) plasmaBoltSprite[y * TEX_SIZE + x] = 0x0028E8FF;
                else if (((x + y) % 2) == 0) plasmaBoltSprite[y * TEX_SIZE + x] = 0x000078D8;
            }
            // Procedural Doomguy Mugshot (64x64)
            uint32_t fCol = 0x0022242A; // Dark portrait backdrop
            adx = abs(dx);
            // Hair (flat-top brown)
            if (y >= 8 && y <= 18 && adx <= 15 - (y < 11 ? (11 - y) * 2 : 0)) {
                fCol = ((x + y) % 3 == 0) ? 0x004A2A14 : 0x00663B1C;
            }
            // Head / Skin
            else if (y >= 17 && y <= 54 && adx <= 15 - max(0, (y - 38) / 3)) {
                int shade = ((x * 5 + y * 3) % 14) - 7;
                fCol = (clamp(218 + shade, 0, 255) << 16) |
                       (clamp(162 + shade, 0, 255) << 8)  |
                        clamp(124 + shade, 0, 255);
                // Furrowed angry eyebrows
                if (y >= 24 && y <= 26 && adx >= 3 && adx <= 11) fCol = 0x003B2010;
                // Eyes (white sclera + dark pupils)
                if (y >= 27 && y <= 30 && adx >= 4 && adx <= 10) {
                    fCol = (adx >= 6 && adx <= 8) ? 0x00181818 : 0x00F4F4F4;
                }
                // Nose bridge & nostrils
                if (y >= 31 && y <= 39 && adx <= 2) fCol = 0x00B87C58;
                if (y == 40 && (adx == 2 || adx == 3)) fCol = 0x006E4228;
                // Gritted teeth / mouth
                if (y >= 44 && y <= 47 && adx <= 8) {
                    fCol = (y == 44 || y == 47 || adx == 8) ? 0x004A1C18 : 0x00EAE6DC;
                }
            }
            // Marine armor collar at bottom
            if (y >= 55 && adx <= 22) {
                fCol = (adx <= 10) ? 0x003A4A36 : 0x004E6648;
            }
            faceSprite[y * TEX_SIZE + x] = fCol;
        }
    }
}

static bool LoadBmpTexture(const char* filepath, vector<uint32_t>& targetBuffer) {
    ifstream file(filepath, ios::binary);
    if (!file.is_open()) return false;

    BITMAPFILEHEADER fileHeader;
    BITMAPINFOHEADER infoHeader;
    file.read(reinterpret_cast<char*>(&fileHeader), sizeof(fileHeader));
    file.read(reinterpret_cast<char*>(&infoHeader), sizeof(infoHeader));

    if (fileHeader.bfType != 0x4D42) return false;
    if (infoHeader.biBitCount != 24 && infoHeader.biBitCount != 32) return false;

    int width  = infoHeader.biWidth;
    int height = abs(infoHeader.biHeight);
    bool topDown = (infoHeader.biHeight < 0);
    int bytesPerPixel = infoHeader.biBitCount / 8;
    int rowPadded = (width * bytesPerPixel + 3) & (~3);

    vector<uint8_t> rawData(rowPadded * height);
    file.seekg(fileHeader.bfOffBits, ios::beg);
    file.read(reinterpret_cast<char*>(rawData.data()), rawData.size());

    targetBuffer.resize(TEX_SIZE * TEX_SIZE);
    for (int y = 0; y < TEX_SIZE; y++) {
        int srcY = (y * height) / TEX_SIZE;
        int rowIdx = topDown ? srcY : (height - 1 - srcY);
        for (int x = 0; x < TEX_SIZE; x++) {
            int srcX = (x * width) / TEX_SIZE;
            int offset = rowIdx * rowPadded + srcX * bytesPerPixel;
            uint8_t b = rawData[offset + 0];
            uint8_t g = rawData[offset + 1];
            uint8_t r = rawData[offset + 2];
            targetBuffer[y * TEX_SIZE + x] = (r << 16) | (g << 8) | b;
        }
    }
    return true;
}

static void LoadWavAsset(const char* filepath, vector<uint8_t>& targetWav) {
    ifstream file(filepath, ios::binary | ios::ate);
    if (!file.is_open()) return;
    streamsize size = file.tellg();
    if (size <= 44) return;
    file.seekg(0, ios::beg);
    targetWav.resize(size);
    file.read(reinterpret_cast<char*>(targetWav.data()), size);
}

void LoadExternalAssets() {
    LoadBmpTexture("assets/wall1.bmp",   textures[1]);
    LoadBmpTexture("assets/wall2.bmp",   textures[2]);
    LoadBmpTexture("assets/wall3.bmp",   textures[3]);
    LoadBmpTexture("assets/wall4.bmp",   textures[4]);
    LoadBmpTexture("assets/door.bmp",    textures[5]);
    LoadBmpTexture("assets/exit.bmp",    textures[6]);
    LoadBmpTexture("assets/floor.bmp",   textures[7]);
    LoadBmpTexture("assets/ceiling.bmp", textures[8]);

    LoadBmpTexture("assets/imp.bmp",       impSprite);
    LoadBmpTexture("assets/cacodemon.bmp", cacoSprite);
    LoadBmpTexture("assets/cyberdemon.bmp", cyberSprite);
    LoadBmpTexture("assets/barrel.bmp",    barrelSprite);
    LoadBmpTexture("assets/medkit.bmp",    medkitSprite);
    LoadBmpTexture("assets/ammo.bmp", ammoSprite);
    LoadBmpTexture("assets/face.bmp", faceSprite);

    LoadWavAsset("assets/shotgun.wav",   sndShotgun);
    LoadWavAsset("assets/chaingun.wav",  sndChaingun);
    LoadWavAsset("assets/plasma.wav",    sndPlasma);
    LoadWavAsset("assets/explosion.wav", sndExplosion);
    LoadWavAsset("assets/pickup.wav",    sndPickup);
}