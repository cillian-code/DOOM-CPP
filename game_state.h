#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <vector>

using namespace std;

const int TEX_SIZE = 64;
const int MAX_MAP_WIDTH = 24;
const int MAX_MAP_HEIGHT = 24;
const uint32_t TRANSPARENT_COLOR = 0x00FF00FF;

enum GameState { STATE_TITLE, STATE_OPTIONS, STATE_PLAYING, STATE_PAUSED };

struct Enemy {
    double x, y;
    int hp;
    int type; // 0 = Imp, 1 = Cacodemon, 2 = Cyberdemon
    bool alive;
    double hitFlashTimer;
    double attackCooldown;
    double shootCooldown;
};

struct Barrel {
    double x, y;
    bool intact;
};

struct Pickup {
    double x, y;
    int type; // 0 = Medkit, 1 = Ammo
    bool active;
};

struct Projectile {
    double x, y;
    double vx, vy;
    bool fromPlayer;
    bool active;
    int damage; // 26 = Player Plasma, 10 = Imp/Caco Fireball, 24 = Cyberdemon Rocket
};

// Display & Menu State
extern int screenWidth;
extern int screenHeight;
extern GameState gameState;
extern int titleMenuIndex;
extern int optionsMenuIndex;
extern int resIndex;
extern const int resWidths[2];
extern const int resHeights[2];
extern int refreshIndex;
extern const int refreshRates[4];
extern bool displayModeChanged;
extern int fpsLimitIndex;
extern const int fpsLimits[4];
extern int fovIndex;
extern const int fovDegrees[4];
extern const double fovPlaneScales[4];
extern double configSavedTimer;

extern bool running;
extern bool keys[256];
extern bool showMinimap;
extern int currentLevel;
extern int currentFPS;
extern double titlePulseTimer;
extern POINT lastMouseClient;

extern vector<uint32_t> pixelBuffer;
extern vector<double> zBuffer;
extern BITMAPINFO bitmapInfo;

// Textures & Sprites
extern vector<uint32_t> textures[9];
extern vector<uint32_t> impSprite;
extern vector<uint32_t> cacoSprite;
extern vector<uint32_t> cyberSprite;
extern vector<uint32_t> barrelSprite;
extern vector<uint32_t> medkitSprite;
extern vector<uint32_t> ammoSprite;
extern vector<uint32_t> fireballSprite;
extern vector<uint32_t> plasmaBoltSprite;
extern vector<uint32_t> faceSprite;

// Sounds
extern vector<uint8_t> sndShotgun;
extern vector<uint8_t> sndChaingun;
extern vector<uint8_t> sndPlasma;
extern vector<uint8_t> sndExplosion;
extern vector<uint8_t> sndHit;
extern vector<uint8_t> sndPickup;
extern vector<uint8_t> sndDoor;
extern vector<uint8_t> sndFireball;

// World & Player State
extern int mapWidth;
extern int mapHeight;
extern int worldMap[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
extern double doorOpenAmount[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
extern int doorState[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];

extern double posX, posY;
extern double dirX, dirY;
extern double planeX, planeY;
extern bool isScoped;
extern double zoomFactor;
extern int playerHealth;
extern int playerAmmo;
extern int killCount;
extern int currentWeapon;
extern double damageFlashTimer;
extern double pickupFlashTimer;
extern double explosionFlashTimer;
extern double weaponBobTimer;
extern double shootCooldown;
extern double muzzleFlashTimer;
extern int chaingunSpinFrame;

extern vector<Enemy> enemies;
extern vector<Barrel> barrels;
extern vector<Pickup> pickups;
extern vector<Projectile> projectiles;

void SaveConfig();
void LoadConfig();

inline uint32_t ShadeColor(uint32_t color, double factor) {
    if (factor < 0.0) factor = 0.0;
    if (factor > 1.0) factor = 1.0;
    uint8_t r = uint8_t(((color >> 16) & 0xFF) * factor);
    uint8_t g = uint8_t(((color >> 8)  & 0xFF) * factor);
    uint8_t b = uint8_t((color         & 0xFF) * factor);
    return (r << 16) | (g << 8) | b;
}