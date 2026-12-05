#include "world.h"
#include "assets.h"
#include <cmath>
#include <algorithm>

int mapWidth = 16;
int mapHeight = 16;
int worldMap[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
double doorOpenAmount[MAX_MAP_HEIGHT][MAX_MAP_WIDTH] = {};
int doorState[MAX_MAP_HEIGHT][MAX_MAP_WIDTH] = {};

double posX = 1.5, posY = 1.5;
double dirX = 1.0, dirY = 0.0;
double planeX = 0.0, planeY = 0.90;
bool isScoped = false;
double zoomFactor = 1.0;

int playerHealth = 100;
int playerAmmo = 40;
int killCount = 0;
int currentWeapon = 1;
double damageFlashTimer = 0.0;
double pickupFlashTimer = 0.0;
double explosionFlashTimer = 0.0;
double weaponBobTimer = 0.0;
double shootCooldown = 0.0;
double muzzleFlashTimer = 0.0;
int chaingunSpinFrame = 0;

vector<Enemy> enemies;
vector<Barrel> barrels;
vector<Pickup> pickups;
vector<Projectile> projectiles;

static const int level1Map[16][16] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,2,2,0,0,0,0,0,3,3,3,0,0,0,1},
    {1,0,2,0,0,0,0,0,0,3,0,0,0,0,0,1},
    {1,0,2,0,0,0,0,0,0,3,0,3,0,0,0,1},
    {1,0,0,0,0,0,4,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,4,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,2,2,0,1},
    {1,0,0,3,0,0,0,0,0,0,0,0,2,0,0,1},
    {1,0,0,3,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,3,3,5,3,3,4,4,0,0,0,0,0,1},
    {1,0,0,3,0,0,0,3,4,0,0,0,0,0,0,1},
    {1,0,0,3,0,0,0,3,0,0,0,3,0,0,0,1},
    {1,0,0,3,3,6,3,3,0,0,0,3,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

static const int level2Map[16][16] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,4,0,0,0,0,0,0,4,0,0,0,1},
    {1,0,1,0,4,0,1,1,1,1,0,4,0,1,0,1},
    {1,0,1,0,0,0,0,0,0,0,0,0,0,1,0,1},
    {1,0,1,1,5,1,1,0,0,1,1,5,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,4,4,0,2,2,0,0,0,0,2,2,0,4,4,1},
    {1,0,0,0,2,0,0,0,0,0,0,2,0,0,0,1},
    {1,0,0,0,2,0,0,0,0,0,0,2,0,0,0,1},
    {1,4,4,0,2,2,0,0,0,0,2,2,0,4,4,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,3,3,3,3,5,3,3,5,3,3,3,3,0,1},
    {1,0,3,0,0,0,0,3,3,0,0,0,0,3,0,1},
    {1,0,3,0,0,0,0,3,3,0,0,0,0,3,0,1},
    {1,0,3,3,6,3,3,3,3,3,3,6,3,3,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Wider 24x24 Cyber-Citadel Arena (Level 3)
static const int level3Map[24][24] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,1},
    {1,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,1},
    {1,0,0,4,4,0,5,0,0,3,3,0,0,3,3,0,0,5,0,4,4,0,0,1},
    {1,0,0,4,0,0,2,0,0,3,0,0,0,0,3,0,0,2,0,0,4,0,0,1},
    {1,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,1},
    {1,2,2,5,2,2,2,0,0,0,0,0,0,0,0,0,0,2,2,2,5,2,2,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,4,4,0,0,0,0,4,4,0,0,0,0,0,0,0,1},
    {1,0,0,3,0,0,0,0,4,0,0,0,0,0,0,4,0,0,0,0,3,0,0,1},
    {1,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,1},
    {1,0,0,3,0,0,0,0,4,0,0,0,0,0,0,4,0,0,0,0,3,0,0,1},
    {1,0,0,0,0,0,0,0,4,4,0,0,0,0,4,4,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,2,2,5,2,2,2,0,0,0,0,0,0,0,0,0,0,2,2,2,5,2,2,1},
    {1,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,1},
    {1,0,0,4,0,0,2,0,0,1,1,5,5,1,1,0,0,2,0,0,4,0,0,1},
    {1,0,0,4,4,0,5,0,0,1,0,0,0,0,1,0,0,5,0,4,4,0,0,1},
    {1,0,0,0,0,0,2,0,0,1,0,0,0,0,1,0,0,2,0,0,0,0,0,1},
    {1,0,0,0,0,0,2,0,0,1,1,6,6,1,1,0,0,2,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

void LoadLevel(int levelNum) {
    currentLevel = levelNum;
    posX = 2.0; posY = 2.0;
    dirX = 1.0; dirY = 0.0;
    isScoped = false;
    zoomFactor = 1.0;
    double basePlane = fovPlaneScales[fovIndex];
    planeX = 0.0; planeY = basePlane;
    projectiles.clear();

    if (levelNum == 3) {
        mapWidth = 24;
        mapHeight = 24;
        for (int y = 0; y < mapHeight; y++) {
            for (int x = 0; x < mapWidth; x++) {
                worldMap[y][x] = level3Map[y][x];
                doorOpenAmount[y][x] = 0.0;
                doorState[y][x] = 0;
            }
        }

        enemies = {
            { 11.5, 4.5,  80,  0, true, 0.0, 0.0, 1.5 }, // Imp
            { 19.5, 2.5,  80,  0, true, 0.0, 0.0, 1.8 }, // Imp
            { 4.5,  11.5, 130, 1, true, 0.0, 0.0, 1.4 }, // Cacodemon
            { 19.5, 11.5, 130, 1, true, 0.0, 0.0, 1.4 }, // Cacodemon
            { 11.5, 11.5, 320, 2, true, 0.0, 0.0, 1.6 }, // CYBERDEMON BOSS 1
            { 11.5, 17.5, 340, 2, true, 0.0, 0.0, 1.3 }, // CYBERDEMON BOSS 2
            { 3.5,  21.5, 90,  0, true, 0.0, 0.0, 1.2 }, // Imp
            { 20.5, 21.5, 140, 1, true, 0.0, 0.0, 1.2 }  // Cacodemon
        };
        barrels = {
            { 9.5, 10.5, true }, { 13.5, 10.5, true },
            { 9.5, 13.5, true }, { 13.5, 13.5, true },
            { 10.5, 16.5, true }, { 12.5, 16.5, true }
        };
        pickups = {
            { 4.5,  4.5,  1, true }, { 19.5, 4.5,  0, true },
            { 11.5, 7.5,  1, true }, { 2.5,  14.5, 0, true },
            { 21.5, 14.5, 1, true }, { 4.5,  19.5, 0, true },
            { 19.5, 19.5, 1, true }, { 11.5, 21.0, 0, true }
        };
        return;
    }

    mapWidth = 16;
    mapHeight = 16;
    const int (*srcMap)[16] = (levelNum == 1) ? level1Map : level2Map;
    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {
            worldMap[y][x] = srcMap[y][x];
            doorOpenAmount[y][x] = 0.0;
            doorState[y][x] = 0;
        }
    }

    if (levelNum == 1) {
        enemies = {
            { 6.5,  2.5, 60,  0, true, 0.0, 0.0, 1.8 },
            { 11.5, 4.5, 60,  0, true, 0.0, 0.0, 2.2 },
            { 8.5,  8.5, 110, 1, true, 0.0, 0.0, 1.5 },
            { 13.5, 11.5, 60, 0, true, 0.0, 0.0, 2.0 },
            { 5.5,  12.0, 120, 1, true, 0.0, 0.0, 1.2 }
        };
        barrels = { { 7.2, 2.5, true }, { 9.2, 8.2, true }, { 13.0, 10.8, true } };
        pickups = {
            { 4.5, 3.5, 1, true }, { 10.5, 2.5, 0, true }, { 2.5, 9.5, 1, true },
            { 12.5, 13.5, 0, true }, { 4.5, 12.5, 1, true }, { 6.5, 12.5, 0, true }
        };
    } else {
        enemies = {
            { 7.5,  1.5, 70,  0, true, 0.0, 0.0, 1.4 },
            { 2.5,  5.5, 110, 1, true, 0.0, 0.0, 1.6 },
            { 12.5, 5.5, 110, 1, true, 0.0, 0.0, 1.5 },
            { 7.5,  7.5, 120, 1, true, 0.0, 0.0, 1.2 },
            { 4.5,  13.0, 90, 0, true, 0.0, 0.0, 1.0 },
            { 11.5, 13.0, 130, 1, true, 0.0, 0.0, 1.0 }
        };
        barrels = { { 7.5, 2.2, true }, { 6.8, 7.5, true }, { 8.2, 7.5, true }, { 11.5, 12.2, true } };
        pickups = {
            { 1.5, 3.5, 1, true }, { 14.5, 3.5, 0, true }, { 7.5, 10.5, 1, true },
            { 1.5, 13.5, 0, true }, { 14.5, 13.5, 1, true }
        };
    }
}

void RespawnGame() {
    playerHealth = 100;
    playerAmmo = 50;
    killCount = 0;
    currentWeapon = 1;
    isScoped = false;
    zoomFactor = 1.0;
    damageFlashTimer = 0.0;
    pickupFlashTimer = 0.0;
    explosionFlashTimer = 0.0;
    shootCooldown = 0.0;
    muzzleFlashTimer = 0.0;
    LoadLevel(1);
}

void DetonateBarrel(int barrelIndex) {
    if (!barrels[barrelIndex].intact) return;
    barrels[barrelIndex].intact = false;
    explosionFlashTimer = 0.22;
    PlaySfx(sndExplosion);

    double bx = barrels[barrelIndex].x;
    double by = barrels[barrelIndex].y;

    for (auto& e : enemies) {
        if (!e.alive) continue;
        if (hypot(e.x - bx, e.y - by) <= 3.5) {
            e.hp -= 95;
            e.hitFlashTimer = 0.2;
            if (e.hp <= 0) { e.alive = false; killCount++; }
        }
    }
    for (int j = 0; j < (int)barrels.size(); j++) {
        if (barrels[j].intact && hypot(barrels[j].x - bx, barrels[j].y - by) <= 2.8) {
            DetonateBarrel(j);
        }
    }
}

void InteractAhead() {
    for (double d = 0.6; d <= 1.6; d += 0.3) {
        int tx = int(posX + dirX * d);
        int ty = int(posY + dirY * d);
        if (tx >= 0 && tx < mapWidth && ty >= 0 && ty < mapHeight) {
            int tile = worldMap[ty][tx];
            if (tile == 5) {
                if (doorState[ty][tx] == 0 || doorState[ty][tx] == -1) {
                    doorState[ty][tx] = 1;
                    PlaySfx(sndDoor);
                } else if (doorState[ty][tx] == 2 || doorState[ty][tx] == 1) {
                    if (int(posX) != tx || int(posY) != ty) {
                        doorState[ty][tx] = -1;
                        PlaySfx(sndDoor);
                    }
                }
                return;
            } else if (tile == 6) {
                PlaySfx(sndPickup);
                int nextLvl = (currentLevel % 3) + 1; // Cycles 1 -> 2 -> 3 -> 1
                LoadLevel(nextLvl);
                return;
            }
        }
    }
}

void FireWeapon() {
    if (shootCooldown > 0.0 || playerAmmo <= 0 || playerHealth <= 0) return;

    playerAmmo--;
    if (currentWeapon == 1) {
        shootCooldown = 0.45;
        muzzleFlashTimer = 0.09;
        PlaySfx(sndShotgun);
    } else if (currentWeapon == 2) {
        shootCooldown = 0.09;
        muzzleFlashTimer = 0.04;
        chaingunSpinFrame++;
        PlaySfx(sndChaingun);
    } else {
        shootCooldown = 0.16;
        muzzleFlashTimer = 0.06;
        PlaySfx(sndPlasma);
        projectiles.push_back({ posX + dirX * 0.4, posY + dirY * 0.4, dirX * 10.5, dirY * 10.5, true, true, 28 });
        return;
    }

    int damage = (currentWeapon == 1) ? (isScoped ? 48 : 35) : (isScoped ? 17 : 13);
    double hitRadius = isScoped ? 0.24 : ((currentWeapon == 1) ? 0.44 : 0.28);
    double maxRange = isScoped ? 24.0 : 16.0;

    for (int b = 0; b < (int)barrels.size(); b++) {
        if (!barrels[b].intact) continue;
        double vx = barrels[b].x - posX;
        double vy = barrels[b].y - posY;
        double forward = vx * dirX + vy * dirY;
        double perp = abs(vx * (-dirY) + vy * dirX);
        if (forward > 0.1 && forward < maxRange && perp <= hitRadius && forward < zBuffer[screenWidth / 2] + 0.25) {
            DetonateBarrel(b);
            return;
        }
    }

    int bestEnemy = -1;
    double bestDist = 1e30;
    for (int i = 0; i < (int)enemies.size(); i++) {
        if (!enemies[i].alive) continue;
        double vx = enemies[i].x - posX;
        double vy = enemies[i].y - posY;
        double dist = hypot(vx, vy);
        if (dist < 0.1 || dist > maxRange) continue;

        double forward = vx * dirX + vy * dirY;
        if (forward <= 0.0) continue;

        double perp = abs(vx * (-dirY) + vy * dirX);
        double targetRadius = (enemies[i].type == 2) ? (hitRadius + 0.22) : hitRadius;
        if (perp <= targetRadius && forward < bestDist && forward < zBuffer[screenWidth / 2] + 0.25) {
            bestDist = forward;
            bestEnemy = i;
        }
    }

    if (bestEnemy != -1) {
        enemies[bestEnemy].hp -= damage;
        enemies[bestEnemy].hitFlashTimer = 0.12;
        if (currentWeapon == 1) PlaySfx(sndHit);
        if (enemies[bestEnemy].hp <= 0) {
            enemies[bestEnemy].alive = false;
            killCount++;
            PlaySfx(sndHit);
        }
    }
}

bool IsTileWalkable(int x, int y) {
    if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight) return false;
    int tile = worldMap[y][x];
    if (tile == 0) return true;
    if (tile == 5 && doorOpenAmount[y][x] > 0.75) return true;
    return false;
}

void RotateCamera(double angle) {
    double oldDirX = dirX;
    dirX = dirX * cos(angle) - dirY * sin(angle);
    dirY = oldDirX * sin(angle) + dirY * cos(angle);
}

static bool HasLineOfSight(double x0, double y0, double x1, double y1) {
    double dx = x1 - x0;
    double dy = y1 - y0;
    double dist = hypot(dx, dy);
    int steps = int(dist * 4.0);
    for (int i = 1; i < steps; i++) {
        double t = double(i) / double(steps);
        int tx = int(x0 + dx * t);
        int ty = int(y0 + dy * t);
        if (!IsTileWalkable(tx, ty)) return false;
    }
    return true;
}

void UpdateGame(double dt, HWND hwnd) {
    if (configSavedTimer > 0.0) configSavedTimer = max(0.0, configSavedTimer - dt);

    if (gameState == STATE_TITLE || gameState == STATE_OPTIONS) {
        titlePulseTimer += dt * 4.0;
        return;
    }
    if (gameState == STATE_PAUSED) return;

    // Smooth scope zoom & dynamic FOV camera plane update
    double targetZoom = (isScoped && playerHealth > 0) ? 2.35 : 1.0;
    zoomFactor += (targetZoom - zoomFactor) * min(1.0, dt * 14.0);
    double effectivePlane = fovPlaneScales[fovIndex] / zoomFactor;
    planeX = -dirY * effectivePlane;
    planeY =  dirX * effectivePlane;

    if (shootCooldown > 0.0) shootCooldown = max(0.0, shootCooldown - dt);
    if (muzzleFlashTimer > 0.0) muzzleFlashTimer = max(0.0, muzzleFlashTimer - dt);
    if (damageFlashTimer > 0.0) damageFlashTimer = max(0.0, damageFlashTimer - dt);
    if (pickupFlashTimer > 0.0) pickupFlashTimer = max(0.0, pickupFlashTimer - dt);
    if (explosionFlashTimer > 0.0) explosionFlashTimer = max(0.0, explosionFlashTimer - dt);

    if (playerHealth > 0 && (currentWeapon == 2 || currentWeapon == 3) && (keys[VK_LBUTTON] || keys[VK_SPACE])) {
        FireWeapon();
    }

    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {
            if (worldMap[y][x] == 5) {
                if (doorState[y][x] == 1) {
                    doorOpenAmount[y][x] += dt * 1.4;
                    if (doorOpenAmount[y][x] >= 1.0) { doorOpenAmount[y][x] = 1.0; doorState[y][x] = 2; }
                } else if (doorState[y][x] == -1) {
                    doorOpenAmount[y][x] -= dt * 1.4;
                    if (doorOpenAmount[y][x] <= 0.0) { doorOpenAmount[y][x] = 0.0; doorState[y][x] = 0; }
                }
            }
        }
    }

    if (playerHealth <= 0) {
        isScoped = false;
        return;
    }

    double moveSpeed = (isScoped ? 2.2 : 3.8) * dt;
    double rotSpeed  = (isScoped ? 1.2 : 2.5) * dt;
    double pad = 0.15;
    bool moving = false;

    if (keys['W'] || keys[VK_UP]) {
        if (IsTileWalkable(int(posX + dirX * (moveSpeed + pad)), int(posY))) posX += dirX * moveSpeed;
        if (IsTileWalkable(int(posX), int(posY + dirY * (moveSpeed + pad)))) posY += dirY * moveSpeed;
        moving = true;
    }
    if (keys['S'] || keys[VK_DOWN]) {
        if (IsTileWalkable(int(posX - dirX * (moveSpeed + pad)), int(posY))) posX -= dirX * moveSpeed;
        if (IsTileWalkable(int(posX), int(posY - dirY * (moveSpeed + pad)))) posY -= dirY * moveSpeed;
        moving = true;
    }
    if (keys['A']) {
        if (IsTileWalkable(int(posX + dirY * (moveSpeed + pad)), int(posY))) posX += dirY * moveSpeed;
        if (IsTileWalkable(int(posX), int(posY - dirX * (moveSpeed + pad)))) posY -= dirX * moveSpeed;
        moving = true;
    }
    if (keys['D']) {
        if (IsTileWalkable(int(posX - dirY * (moveSpeed + pad)), int(posY))) posX -= dirY * moveSpeed;
        if (IsTileWalkable(int(posX), int(posY + dirX * (moveSpeed + pad)))) posY += dirX * moveSpeed;
        moving = true;
    }

    if (moving) weaponBobTimer += dt * 9.0;

    double rot = 0.0;
    if (keys[VK_LEFT])  rot -= rotSpeed;
    if (keys[VK_RIGHT]) rot += rotSpeed;

    if (GetForegroundWindow() == hwnd) {
        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        POINT center = { clientRect.right / 2, clientRect.bottom / 2 };
        ClientToScreen(hwnd, &center);

        POINT mousePos;
        GetCursorPos(&mousePos);
        int deltaX = mousePos.x - center.x;
        if (deltaX != 0) {
            double sens = isScoped ? 0.0010 : 0.0022;
            rot += deltaX * sens;
            SetCursorPos(center.x, center.y);
        }
    }

    if (rot != 0.0) RotateCamera(rot);

    for (auto& p : pickups) {
        if (!p.active) continue;
        if (hypot(posX - p.x, posY - p.y) < 0.65) {
            if (p.type == 0 && playerHealth < 100) {
                playerHealth = min(100, playerHealth + 30);
                p.active = false;
                pickupFlashTimer = 0.14;
                PlaySfx(sndPickup);
            } else if (p.type == 1) {
                playerAmmo += 15;
                p.active = false;
                pickupFlashTimer = 0.14;
                PlaySfx(sndPickup);
            }
        }
    }

    for (auto& proj : projectiles) {
        if (!proj.active) continue;
        proj.x += proj.vx * dt;
        proj.y += proj.vy * dt;

        if (!IsTileWalkable(int(proj.x), int(proj.y))) {
            proj.active = false;
            continue;
        }

        if (proj.fromPlayer) {
            for (int b = 0; b < (int)barrels.size(); b++) {
                if (barrels[b].intact && hypot(proj.x - barrels[b].x, proj.y - barrels[b].y) < 0.45) {
                    proj.active = false;
                    DetonateBarrel(b);
                    break;
                }
            }
            if (!proj.active) continue;

            for (auto& e : enemies) {
                double hitRad = (e.type == 2) ? 0.68 : 0.48;
                if (e.alive && hypot(proj.x - e.x, proj.y - e.y) < hitRad) {
                    proj.active = false;
                    e.hp -= proj.damage;
                    e.hitFlashTimer = 0.12;
                    if (e.hp <= 0) { e.alive = false; killCount++; PlaySfx(sndHit); }
                    break;
                }
            }
        } else {
            if (hypot(proj.x - posX, proj.y - posY) < 0.45) {
                proj.active = false;
                playerHealth = max(0, playerHealth - proj.damage);
                damageFlashTimer = 0.22;
                PlaySfx(sndHit);
            }
        }
    }

    projectiles.erase(
        remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.active; }),
        projectiles.end()
    );

    for (auto& e : enemies) {
        if (e.hitFlashTimer > 0.0) e.hitFlashTimer = max(0.0, e.hitFlashTimer - dt);
        if (!e.alive) continue;
        if (e.attackCooldown > 0.0) e.attackCooldown = max(0.0, e.attackCooldown - dt);
        if (e.shootCooldown > 0.0) e.shootCooldown = max(0.0, e.shootCooldown - dt);

        double dx = posX - e.x;
        double dy = posY - e.y;
        double dist = hypot(dx, dy);

        double detectRange = (e.type == 2) ? 14.0 : 9.5;
        if (dist < detectRange && dist > 0.85) {
            double baseSpd = (e.type == 2) ? 2.15 : ((e.type == 1) ? 1.95 : 1.65);
            double enemySpeed = baseSpd * dt;
            double stepX = (dx / dist) * enemySpeed;
            double stepY = (dy / dist) * enemySpeed;

            if (IsTileWalkable(int(e.x + stepX * 2.5), int(e.y))) e.x += stepX;
            if (IsTileWalkable(int(e.x), int(e.y + stepY * 2.5))) e.y += stepY;

            double maxShootDist = (e.type == 2) ? 13.5 : 9.0;
            if (dist > 2.4 && dist < maxShootDist && e.shootCooldown <= 0.0 && HasLineOfSight(e.x, e.y, posX, posY)) {
                if (e.type == 2) {
                    // Cyberdemon fires high-speed rockets
                    double speed = 8.4;
                    projectiles.push_back({ e.x, e.y, (dx / dist) * speed, (dy / dist) * speed, false, true, 24 });
                    e.shootCooldown = 1.65;
                    PlaySfx(sndExplosion);
                } else {
                    double speed = (e.type == 1) ? 6.4 : 5.2;
                    projectiles.push_back({ e.x, e.y, (dx / dist) * speed, (dy / dist) * speed, false, true, 10 });
                    e.shootCooldown = (e.type == 1) ? 2.1 : 2.6;
                    PlaySfx(sndFireball);
                }
            }
        } else if (dist <= 0.95 && e.attackCooldown <= 0.0) {
            int meleeDmg = (e.type == 2) ? 28 : ((e.type == 1) ? 16 : 12);
            playerHealth = max(0, playerHealth - meleeDmg);
            damageFlashTimer = 0.22;
            e.attackCooldown = 1.1;
            PlaySfx(sndHit);
        }
    }
}