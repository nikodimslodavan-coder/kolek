#pragma once

namespace kolek {

constexpr int   TILE        = 16;
constexpr int   VIEW_W      = 480;
constexpr int   VIEW_H      = 272;

constexpr float GRAVITY     = 1120.0f;
constexpr float MAX_FALL    = 430.0f;
constexpr float RUN_SPEED   = 138.0f;
constexpr float JUMP_SPEED  = 305.0f;
constexpr float CLIMB_SPEED = 78.0f;

constexpr int   MAG_SIZE       = 8;      // патронов в дробовике
constexpr float SHOT_COOLDOWN  = 0.40f;
constexpr float RELOAD_FULL    = 2.00f;  // полная перезарядка восьми патронов
constexpr float RELOAD_WAIT    = 1.00f;  // секунда полной неподвижности до перезарядки
constexpr float SHOT_RANGE     = 640.0f; // выстрел на всю длину экрана
constexpr int   PELLET_COUNT   = 7;      // дробин в залпе
constexpr float SHOT_SPREAD    = 0.032f; // шаг разброса: крайние дроби уходят на ~±5.5°
constexpr float AIM_DIAG       = 0.5235987756f; // 30°: наклон прицела вверх/вниз
constexpr float RECOIL_KICK    = 180.0f; // отдача толкает Коляна назад
constexpr int   START_LIVES      = 3;
constexpr int   LIFE_BONUS_SCORE = 10000; // каждые 10000 очков — +1 жизнь
constexpr float BULLET_SPEED  = 69.2f * 1.2f;  // +20% к прежним 69.2 px/s
constexpr float PISTOL_THUG_SPEED = BULLET_SPEED * 0.9f;  // на 10% медленнее пули
// Пуля обязана быть медленнее Коляна, иначе от неё нельзя уйти.
static_assert(BULLET_SPEED < RUN_SPEED, "bullet must be slower than Kolya");
static_assert(PISTOL_THUG_SPEED < BULLET_SPEED,
              "pistol thug must be slower than his bullet");
constexpr float DEATH_TIME     = 2.6f;   // пауза с анимацией смерти
constexpr float CHASE_RADIUS   = 34.0f;  // «два шага» до Коляна
constexpr float PLAYER_H       = 30.0f;  // Колян в полтора раза выше прежнего

// DEV-чит: Ctrl+R создаёт секретную дверь в выбор уровней.
// Перед релизом достаточно поставить false и убрать экран выбора.
constexpr bool DEV_SECRET_LEVELS = true;

constexpr int   CUP_SCORE      = 1000;   // кубок-трофей
constexpr int   BOSS_SCORE     = 5000;   // гигантский браток на парковке
constexpr int   BOSS_HP        = 70;     // 10 залпов по 7 дробин
constexpr float BOSS_W         = 32.0f;  // в 2.5 раза меньше прежнего гиганта
constexpr float BOSS_H         = 96.0f;  // 80 x 240 -> 32 x 96
constexpr float BOSS_SPEED     = 65.0f;  // в 2.5 раза быстрее прежних 26 px/s
constexpr float BOSS_THROW_CD  = 2.6f;   // пауза между гранатами
constexpr float BOSS_BLAST_R   = 36.0f;  // радиус взрыва гранаты
// Крыша особняка (восьмой уровень): тот же босс, но в экзоскелете — вдвое
// живучее, в полтора раза быстрее и на 6% чаще швыряет гранаты во все стороны.
constexpr int   BOSS8_HP       = BOSS_HP * 2;        // 140 HP
constexpr float BOSS8_SPEED    = BOSS_SPEED * 1.5f;  // 97.5 px/s
constexpr float BOSS8_THROW_CD = BOSS_THROW_CD / 1.06f;
constexpr float JEEP_X         = 396.0f; // джип на парковке — роль двери
constexpr float JEEP_W         = 72.0f;  // зона, где Колян садится в машину
constexpr float JEEP_DOOR_H    = 32.0f;
constexpr int   GRENADIER_HP   = 3;      // метатель гранат в окне
constexpr float GRENADIER_CD   = 3.4f;   // пауза между гранатами
constexpr float GRENADIER_RANGE = 300.0f;// с какой дистанции он бросает

// Заброшенный особняк (седьмой уровень): пять этажей и крыша.
constexpr int MANSION_FLOOR_ROWS[] = { 8, 18, 28, 38, 48, 58 };
constexpr int MANSION_FLOOR_COUNT = 6;
constexpr float MANSION_MONSTER_SPEED_MUL = 2.0f;  // монстры вдвое быстрее
constexpr float MANSION_AGGRO_MUL = 1.15f;        // +15% к дистанции агрессии
constexpr float MANSION_SUITCASE_INTERVAL = 4.0f; // чемоданы на 2-м и 5-м этажах
// паук, браток с битой, браток с пистолетом, доберман, босс, метатель гранат
constexpr int   KILL_SCORE[6]  = {200, 100, 300, 250, BOSS_SCORE, 400};
constexpr int   DIAMOND_SCORE  = 5000;  // бриллиант из поверженного босса крыши
constexpr int   DIAMOND_DROPS  = 5;     // сколько бриллиантов выпадает
constexpr int   GOLD_SCORE     = 2500;  // золотой слиток из босса парковки
constexpr int   GOLD_DROPS     = 5;     // сколько слитков выпадает
constexpr int   LEXA_JEWELS    = 7;     // разных украшений из Лёхи
constexpr int   JEWEL_SCORE[6] = {200, 400, 600, DIAMOND_SCORE, GOLD_SCORE, 0};
constexpr float MASK_TIME      = 3.2f;  // анимация снятия маски с трупа
constexpr float CASE_TIME      = 3.4f;  // анимация открытия чемодана

enum GameState {
    ST_TITLE = 0, ST_PLAY = 1, ST_WIN = 2, ST_DYING = 3, ST_GAMEOVER = 4,
    ST_SETTINGS = 5, ST_SLIDE = 6, ST_LEVEL_SELECT = 7,
    ST_MULTIPLAYER = 8, ST_LOBBY = 9, ST_MASK = 10, ST_CASE = 11
};

constexpr int AVATAR_COUNT = 6;
constexpr int NET_MAX_PLAYERS = 4;

// Сетевой DEATHMATCH: у каждого 100 HP, дробина снимает 10, бой до 10 фрагов.
constexpr int   DM_HP          = 100;
constexpr int   DM_PELLET_DMG  = 10;
constexpr int   DM_FRAG_LIMIT  = 10;
constexpr float DM_RESPAWN_TIME = 1.8f;
// Бронежилет держит шесть попаданий: каждое гасит свою дробину.
constexpr int   DM_ARMOR_HITS  = 6;
// Автомат: очередь по одному меткому выстрелу, магазин на 30 патронов.
constexpr int   DM_RIFLE_MAG   = 30;
constexpr int   DM_RIFLE_DMG   = 7;
constexpr float DM_RIFLE_COOLDOWN = 0.11f;
constexpr float DM_RIFLE_SPREAD   = 0.02f;
constexpr float DM_RIFLE_RELOAD   = 1.30f;
enum DeathCause {
    DEATH_SPIDER = 0, DEATH_BAT = 1, DEATH_BULLET = 2, DEATH_DOBERMAN = 3,
    DEATH_FALL = 4, DEATH_BOSS = 5, DEATH_GRENADE = 6, DEATH_SUITCASE = 7
};

enum ExitAction { EXIT_NONE, EXIT_LEVEL, EXIT_GAME };

} // namespace kolek
