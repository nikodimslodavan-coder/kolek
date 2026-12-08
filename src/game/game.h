#pragma once

#include "core/constants.h"
#include "core/types.h"
#include "core/level.h"
#include "core/input.h"
#include "input/controls.h"
#include "input/touch_controls.h"
#include "net/net.h"
#include <SDL.h>
#include <cmath>
#include <string>
#include <vector>

namespace kolek {

enum NetMode {
    NET_OFF = 0,
    NET_HOST = 2,
    NET_CLIENT = 3
};

struct NetPlayer {
    int id = 0;
    std::string name;
    int avatar = 0;
    bool host = false;
    bool local = false;
    std::string endpoint;
    // DEATHMATCH: очки, здоровье, броня и таймер возрождения.
    int frags = 0;
    int hp = DM_HP;
    int armor = DM_ARMOR_HITS;
    float respawnTimer = 0;
};

struct RemotePlayer {
    int id = 0;
    std::string name;
    int avatar = 0;
    Body body;
    float targetX = 0, targetY = 0;
    float muzzle = 0;
    // DEATHMATCH: здоровье, броня и фраги для подписей над головой.
    int frags = 0;
    int hp = DM_HP;
    int armor = DM_ARMOR_HITS;
};

struct ChatLine {
    std::string sender;
    std::string text;
    float age = 0;
};

struct Game {
    struct Palette {
        SDL_Color coat, coatDark, pants, shoe, skin, hair, accent, eye;
    };

    SDL_Renderer* ren = nullptr;
    Level lvl;
    Body player;
    std::vector<CupItem> cups;
    std::vector<Jewel> jewelry;
    std::vector<ScorePopup> popups;
    std::vector<Decor> decor;
    std::vector<RectF> rugs;
    std::vector<Particle> parts;
    std::vector<Tracer> tracers;
    std::vector<Bullet> bullets;
    std::vector<Grenade> grenades;
    std::vector<Suitcase> suitcases;
    std::vector<Light> lights;
    std::vector<Monster> monsters;

    RectF door{};
    RectF checkpoint{};
    int state = ST_TITLE;
    Controls controls;
    TouchControls touch;
    int menuIndex = 0;
    int settingsIndex = 0;
    int settingsSlot = 0;         // 0 или 1 — какую из двух клавиш меняем
    int bindTarget = -1;          // действие, ждущее новую клавишу
    int bindSlot = 0;             // слот переназначаемой клавиши
    bool quitRequested = false;   // «Выход» в главном меню
    ExitAction exitAction = EXIT_NONE;
    bool exitAccepted = false;    // по умолчанию выбрана отмена
    // После отмены выхода из игры следующий запрос закрывает её сразу.
    bool exitSkipPrompt = false;
    bool persistControls = true;  // не трогать файл в служебных режимах

    // Слайды между уровнями.
    std::vector<std::string> slideTexts;
    int slideIndex = 0;
    int slideNextLevel = -1;
    bool slideWallScene = false;  // слайд-«фотография» стены с надписью
    bool slideInLevel = false;    // слайд на арене: после него продолжается бой
    int slideResumeStage = 0;     // какую стадию крыши запустить после слайда

    // Крыша особняка: четыре стадии финального боя.
    int roofStage = 0;            // 1 — экзоскелет, 2 — пистолеты,
                                  // 3 — гранатомётчики, 4 — Лёха
    bool roofExoDead = false;
    bool roofMaskPlayed = false;
    bool roofMaskThud = false;
    float maskTimer = 0;
    float caseTimer = 0;          // анимация открытия чемодана Лёхи

    // DEV: секретная дверь и экран выбора уровня (Ctrl+R).
    RectF secretDoor{};
    bool secretDoorActive = false;
    int levelSelectIndex = 0;
    int levelIndex = 0;
    int cupsGot = 0;
    int kills = 0;
    int score = 0;
    int lives = START_LIVES;
    int nextLifeScore = LIFE_BONUS_SCORE;  // порог следующей бонусной жизни
    int deathCause = DEATH_SPIDER;
    float deathTimer = 0;
    bool bossDefeated = false;    // босс парковки повержен

    int mag = MAG_SIZE;
    bool reloading = false;
    float shootCd = 0, reloadTimer = 0, reloadDuration = RELOAD_FULL;
    float standStill = 0, muzzle = 0, gunKick = 0;
    bool prevSpacePressed = false;
    bool jumpEdge = false;

    float camX = 0, camY = 0, timeSec = 0;
    float suitcaseTimer = 0;      // вокзал/особняк: пауза до чемодана
    int suitcaseSpot = 0;         // вокзал/особняк: следующая точка падения
    float shake = 0, hurtFlash = 0, winDelay = 0;
    float introTimer = 0, titleBlink = 0;
    float shakeX = 0, shakeY = 0;
    float demoJump = 0;

    // --- локальная сеть (Google Nearby Connections, только Android) ---------
    int netMode = NET_OFF;
    int netLocalId = 0;
    int netHostId = 0;
    bool netGame = false;
    uint32_t netSeed = 0;
    float netSendTimer = 0;
    float netWorldTimer = 0;
    int netMonsterId = 0;         // стабильные id монстров для снимков мира
    std::string netHostEndpoint;
    std::string netStatus;
    bool netConnecting = false;
    int netPendingAction = 0;     // 1 — создать лобби, 2 — найти после разрешений
    std::string playerName = "КОЛЯН";
    int avatarIndex = 0;
    std::vector<NetPlayer> netPlayers;
    std::vector<RemotePlayer> netRemotes;
    std::vector<ChatLine> netChat;
    std::string chatInput;
    int mpFocus = 0;              // 0 — имя, 1 — создать лобби, 2 — найти
    int textEdit = 0;             // 0 — нет, 1 — имя, 2 — чат
    int mpMode = 0;               // 0 — кооператив, 1 — DEATHMATCH
    int dmHp = DM_HP;             // локальное здоровье в DEATHMATCH
    int dmArmor = DM_ARMOR_HITS;  // прочность бронежилета
    int dmFrags = 0;              // локальные фраги
    int dmWeapon = 0;             // 0 — дробовик, 1 — автомат
    int dmAmmo[2] = {MAG_SIZE, DM_RIFLE_MAG}; // патроны по оружиям
    float dmRespawn = 0;          // косметический отсчёт до возрождения
    int dmWinnerId = 0;           // 0 — матч идёт, иначе победитель
    float dmScoreTimer = 0;       // хост: период рассылки таблицы фрагов

    SDL_Texture* glowTex = nullptr;
    SDL_Texture* vignetteTex = nullptr;

    uint32_t rngState = 0x1a2b3c4du;
    SDL_Color wallPalette[7];

    bool init(SDL_Renderer* r);
    void resetWorld(int index);
    int  spawnBossLoot(float cx, float feetY, int type);
    int  spawnLootSpread(float cx, float feetY, const std::vector<int>& types);
    void spawnLexaLoot(float cx, float feetY);
    void spawnRoofFoe(int type, int tx, int ty);
    void beginRoofStage(int stage);
    bool checkRoofStages();
    void beginMaskSlide();
    void beginCaseCutscene();
    void beginCaseSlide();
    void startGame();
    void assignBind(SDL_Scancode sc);
    void loadControls();
    void saveControls() const;
    void update(float dt, const Input& in);
    void requestExit(ExitAction action);
    void render();

    // --- геймплей -----------------------------------------------------------
    void updatePlayer(float dt, const Input& in);
    void updateMonsters(float dt);
    void updateSpider(Monster& m, float dt, float dxp);
    void updateBullets(float dt);
    void updateGrenades(float dt);
    void updateSuitcases(float dt);
    void spawnFallingSuitcase();
    void spawnMansionSuitcase();
    void throwBossGrenade(const Body& b);
    void throwBossGrenade4(const Body& b);
    void throwWindowGrenade(const Body& b);
    void explodeGrenade(const Grenade& g);
    void updateWeapon(float dt, const Input& in);
    void updateParticles(float dt);
    void updateTracers(float dt);
    void updateCamera(float dt);
    void snapCamera();
    void updateDeath(float dt);
    void checkPickups();
    void checkLifeBonus();
    void takeCup(int index, bool local);
    void checkDoor(float dt);
    void advanceLevel();
    void beginSlides(int nextLevel);
    void toggleSecretDoor();
    void respawnPlayer();
    void killPlayer(int cause);
    void fireShot(const Input& in);
    void damageMonster(Monster& m, int dmg, float dirX);
    void addScorePopup(int value, SDL_Color color);
    void addLifePopup();
    void updateScorePopups(float dt);
    void addLight(float x, float y, float r, SDL_Color c, float a);
    void spawnDust(float x, float y, int n, SDL_Color c);
    void spawnSparkle(float x, float y, int n, SDL_Color c);
    void spawnConfetti();

    // --- сеть и лобби -------------------------------------------------------
    Palette avatarPalette(int avatar) const;
    void updateNetwork(float dt);
    void handleNetEvent(const NetEvent& ev);
    void netSendHost(const std::string& msg);
    void netBroadcast(const std::string& msg);
    void mpBeginHost();
    void mpBeginJoin();
    void mpCancelToMenu();
    void mpLeaveLobby(bool toTitle = false);
    void mpStartGame();
    void mpStartCoop(uint32_t seed, int level, int mode = 0);
    void mpToggleMode();
    void updateDeathmatch(float dt, const Input& in);
    void dmSwitchWeapon();
    int weaponMagSize() const;
    float weaponReloadTime(int missing) const;
    void mpDmHostFire(int shooterId, float ox, float oy, float ang, int facing,
                      int weapon = 0);
    void mpDmApplyHit(int targetId, int shooterId, int hp, bool dead,
                      float hx, float hy, int armor);
    void mpDmRespawn(int id, float x, float y, int hp, int armor);
    void mpDmBroadcastScore();
    void mpDmApplyScore(const std::string& list);
    void mpDmDrawTracers(float ox, float oy, float ang, int weapon = 0);
    float mpDmSpawnX(int id) const;
    void mpAddChat(const std::string& sender, const std::string& text);
    void mpSendChat();
    void mpBroadcastLobby();
    void mpApplyLobby(const std::string& field, int mode = -1);
    void mpRefreshRemotes();
    void mpSpawnRemotes();
    void mpSendPosition();
    void mpSendShot();
    void mpSendCup(int index);
    void mpTakeRemoteCup(int index);
    void mpSendFire(float ox, float oy, float aimAng, int facing,
                    int weapon = 0);
    void mpApplyRemoteFire(int id, float ox, float oy, float aimAng, int facing);
    void mpSendJewel(int index);
    void mpApplyRemoteJewel(int index);
    std::string mpBuildWorld();
    void mpSendWorld();
    void mpApplyWorld(const std::string& data);
    void updateClientMonsters(float dt);
    void mpPlayerDisconnected(const std::string& endpoint);
    NetPlayer* mpPlayerByEndpoint(const std::string& endpoint);
    NetPlayer* mpPlayerById(int id);
    void mpBeginNameEdit();
    void mpBeginChatEdit();
    void mpEndTextEdit();
    void mpAppendText(const char* text);
    bool mpTextKey(SDL_Scancode sc);
    bool textInputActive() const { return textEdit != 0; }

    // --- рисование ----------------------------------------------------------
    int sx(float wx) const { return static_cast<int>(std::lround(wx - camX + shakeX)); }
    int sy(float wy) const { return static_cast<int>(std::lround(wy - camY + shakeY)); }
    void fillW(float wx, float wy, float ww, float hh, SDL_Color c);
    void fillCircle(int cx, int cy, int r, SDL_Color c);
    void fillTriangle(int ax, int ay, int bx, int by, int cx, int cy, SDL_Color c);
    void drawCupIcon(int x, int y, float bob);

    void drawWallpaper();
    void drawTechnicalWallpaper();
    void drawLobbyWallpaper();
    void drawParkingWallpaper();
    void drawSawmillWallpaper();
    void drawStationWallpaper();
    void drawMansionWallpaper();
    void drawRoofWallpaper();
    void drawTiles();
    void drawBrick(int x, int y, int tx, int ty);
    void drawFloorTile(int x, int y, int tx, int ty);
    void drawTableTile(int x, int y, int tx, int ty);
    void drawStumpTile(int x, int y, int tx, int ty);
    void drawStepTile(int x, int y, int tx, int ty);
    void drawLadder(int x, int y);
    void drawPitTile(int x, int y, int tx, int ty);
    void drawRugs();
    void drawDecor();
    void drawWindow(int wx, int wy);
    void drawPainting(int wx, int wy, int variant);
    void drawSconce(int wx, int wy);
    void drawChandelier(int wx, int wy);
    void drawShelf(int wx, int wy);
    void drawMirror(int wx, int wy);
    void drawClock(int wx, int wy);
    void drawEmergencyLamp(int wx, int wy);
    void drawStepLadder(int wx, int wy);
    void drawTechPipes(int wx, int wy);
    void drawTechVent(int wx, int wy);
    void drawTechBox(int wx, int wy);
    void drawTechSign(int wx, int wy);
    void drawCableCoil(int wx, int wy);
    void drawDoor();
    void drawElevatorDoor();
    void drawSecretDoor();
    void drawCups();
    void drawJewelry();
    void drawJewelIcon(int x, int y, int type, float bob);
    void drawMonsters();
    void drawSpider(const Monster& m);
    void drawBatThug(const Monster& m);
    void drawPistolThug(const Monster& m);
    void drawGrenadier(const Monster& m);
    void drawDoberman(const Monster& m);
    void drawBoss(const Monster& m);
    void drawRoofBoss(const Monster& m);
    void drawLexa(const Monster& m);
    void drawMaskCutscene();
    void drawCaseCutscene();
    void drawBullets();
    void drawGrenades();
    void drawSuitcases();
    void drawGuy(const Body& b, const Palette& p, int avatar = 0,
                 bool remote = false, float muzzleOverride = -1.0f);
    void drawParticles();
    void drawTracers();
    void drawGlows();
    void drawVignette();
    void drawScorePopups();
    void drawHUD();
    void drawTouchControls();
    void drawDeathOverlay();
    void drawTitleScreen();
    void drawMultiplayerScreen();
    void drawLobbyScreen();
    void drawAvatarIcon(int avatar, int x, int y, int scale = 2);
    void drawLobbyChat();
    void drawSettingsScreen();
    void drawSlideScreen();
    void drawSlideWall();
    void drawLevelSelectScreen();
    void drawWinScreen();
    void drawGameOverScreen();
    void drawExitConfirmation();

    // --- служебное ----------------------------------------------------------
    void screenshot(const char* path);
    void makeScenarios();
    void runSmoke();
};

} // namespace kolek
