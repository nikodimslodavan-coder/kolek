#include "game/game.h"
#include "core/math.h"
#include "core/physics.h"
#include "data/levels.h"

namespace kolek {

void Game::runSmoke()
{
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();

    bool startFirstFloor = std::fabs((player.y + player.h) - 32 * 16.0f) < 1.0f;
    bool doorBasement = (door.w > 0 && door.y >= 39 * 16.0f - 0.1f &&
                         door.y + door.h >= 42 * 16.0f - 0.1f &&
                         door.x > 150 * 16.0f);
    SDL_Log("start: feet=%.1f firstfloor=%d; door: x=%.0f y=%.0f basement=%d",
            player.y + player.h, startFirstFloor ? 1 : 0, door.x, door.y,
            doorBasement ? 1 : 0);

    // 1. Обычный бег вправо с прыжками (проверка физики и столкновений).
    for (int i = 0; i < 600; ++i) {
        Input in;
        in.right = i < 520;
        in.spacePressed = (i % 70 == 20);
        in.jumpHeld = (i % 70 >= 20 && i % 70 < 34);
        update(1.0f / 120.0f, in);
    }
    SDL_Log("run: x=%.1f y=%.1f cups=%d", player.x, player.y, cupsGot);

    // 2. Подъём по ступеням-зигзагу из подвала до верхней галереи.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 48 * 16.0f + 3.0f;
    player.y = 42 * 16.0f - PLAYER_H;
    player.facing = 1;
    snapCamera();

    bool climbed = false;
    for (int i = 0; i < 4000; ++i) {
        Input in;
        in.jumpHeld = true;
        if (player.grounded && player.jumpBuf <= 0.0f) in.spacePressed = true;
        update(1.0f / 120.0f, in);
        if (player.y + player.h <= 130.0f) {
            climbed = true;
            break;
        }
    }
    bool camOk = (camY < 80.0f);
    SDL_Log("stairs: y=%.1f climbed=%d camY=%.1f", player.y, climbed ? 1 : 0, camY);

    // 2a. Ступень держит: со стрелкой вниз Колян не проваливается сквозь неё.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 48 * 16.0f + 3.0f;
    player.y = 39 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.grounded = true;
    snapCamera();
    float startFeet = player.y + player.h;
    for (int i = 0; i < 150; ++i) {
        Input in;
        in.down = true;
        in.lookDown = true;
        update(1.0f / 120.0f, in);
    }
    bool stepHeld = (player.grounded &&
                     std::fabs((player.y + player.h) - startFeet) < 1.5f);
    SDL_Log("stephold: feet=%.1f stayed=%d", player.y + player.h,
            stepHeld ? 1 : 0);

    // 2a2. Зигзаг ступеней: шагнув с верхней ступени, Колян падает
    // на следующую нижнюю, а не сквозь неё.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 1474.0f;          // над ступенью ряда 21, мимо ряда 19
    player.y = 19 * 16.0f - PLAYER_H;
    player.facing = 1;
    snapCamera();
    float fallFrom = player.y + player.h;
    for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
    bool stairFall = (player.grounded &&
                      std::fabs((player.y + player.h) - 21 * 16.0f) < 1.5f);
    SDL_Log("stairfall: from=%.0f to=%.0f caught=%d", fallFrom,
            player.y + player.h, stairFall ? 1 : 0);

    // 2a3. Паук ползёт по потолку и спускается на паутине над Коляном.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 99.0f;
    monsters.clear();
    {
        Monster m;
        m.type = 0;
        m.b.w = 16;
        m.b.h = 18;
        m.b.x = 80.0f;
        m.b.y = 420.0f;          // потолок стартового зала (ряд 25)
        m.ceilingY = m.b.y;
        m.b.facing = 1;
        m.hp = m.maxHp = 3;
        monsters.push_back(m);
    }
    float spiderLow = 420.0f;
    bool spiderWebbed = false;
    player.invuln = 0.0f;
    for (int i = 0; i < 6; ++i) {
        update(1.0f / 120.0f, Input{});
        if (!monsters.empty() && monsters.front().webState != 0)
            spiderWebbed = true;
    }
    // Отбегаем: паук должен спуститься, повисеть и вернуться на потолок.
    player.x += 150.0f;
    player.invuln = 99.0f;
    for (int i = 0; i < 300; ++i) {
        update(1.0f / 120.0f, Input{});
        if (!monsters.empty()) {
            if (monsters.front().webState != 0) spiderWebbed = true;
            spiderLow = std::max(spiderLow, monsters.front().b.y);
        }
    }
    bool spiderBack = (!monsters.empty() && monsters.front().webState == 0 &&
                       monsters.front().b.y <= 421.0f);
    bool spiderOk = spiderWebbed && spiderLow > 460.0f && spiderBack;
    SDL_Log("spider: webbed=%d low=%.0f back=%d ok=%d", spiderWebbed ? 1 : 0,
            spiderLow, spiderBack ? 1 : 0, spiderOk ? 1 : 0);
    monsters.clear();

    // 2a4. Паук ползёт по потолку, пока Колян далеко и паутину не тянет.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.grounded = true;
    player.invuln = 99.0f;
    monsters.clear();
    {
        Monster m;
        m.type = 0;
        m.b.w = 16;
        m.b.h = 18;
        m.b.x = 100 * 16.0f;
        m.b.y = 420.0f;          // потолок нижней галереи (ряд 25)
        m.ceilingY = m.b.y;
        m.b.facing = 1;
        m.hp = m.maxHp = 3;
        monsters.push_back(m);
    }
    float crawlFrom = monsters.front().b.x;
    for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
    float crawlTo = monsters.empty() ? crawlFrom : monsters.front().b.x;
    bool spiderCrawl = (!monsters.empty() && monsters.front().webState == 0 &&
                        std::fabs(crawlTo - crawlFrom) > 20.0f &&
                        std::fabs(monsters.front().b.y - 420.0f) < 0.5f);
    SDL_Log("spidercrawl: from=%.0f to=%.0f crawl=%d", crawlFrom, crawlTo,
            spiderCrawl ? 1 : 0);
    monsters.clear();

    // 2b. Браток с пистолетом: ускоренная пуля долетает и убивает,
    //     но остаётся медленнее Коляна.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 0;
    snapCamera();
    monsters.clear();
    bullets.clear();
    {
        Monster m;
        m.type = 2;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = player.x + 90.0f;
        m.b.y = 482.0f + 4.0f;
        m.b.facing = -1;
        m.hp = m.maxHp = 3;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        m.throwCd = 0.0f;
        monsters.push_back(m);
    }
    bool bulletThrown = false;
    float bulletVx = 0.0f;
    for (int i = 0; i < 40 && !bulletThrown; ++i) {
        update(1.0f / 120.0f, Input{});
        if (!bullets.empty()) {
            bulletThrown = true;
            bulletVx = bullets.front().vx;
        }
    }
    bool bulletSlowerThanPlayer = (BULLET_SPEED < RUN_SPEED);
    bool bulletSpeedOk = bulletThrown &&
                         std::fabs(std::fabs(bulletVx) - BULLET_SPEED) < 0.01f &&
                         bulletSlowerThanPlayer;
    for (int i = 0; i < 700 && state == ST_PLAY; ++i)
        update(1.0f / 120.0f, Input{});
    bool bulletKill = (state == ST_DYING && deathCause == DEATH_BULLET);
    SDL_Log("bullet: thrown=%d speed=%.2f/%.2f slower=%d kill=%d cause=%d",
            bulletThrown ? 1 : 0, std::fabs(bulletVx), BULLET_SPEED,
            bulletSlowerThanPlayer ? 1 : 0, bulletKill ? 1 : 0, deathCause);
    state = ST_PLAY;

    // 2b2. Браток с пистолетом не разворачивается к Коляну на одной линии
    //      и стреляет не чаще одного раза в две секунды.
    monsters.clear();
    bullets.clear();
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 96 * 16.0f - 60.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 99.0f;
    snapCamera();
    {
        Monster m;
        m.type = 2;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = 96 * 16.0f;
        m.b.y = 482.0f + 4.0f;
        m.b.facing = 1;
        m.hp = m.maxHp = 3;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        m.throwCd = 0.0f;
        monsters.push_back(m);
    }
    // Колян стоит позади стрелка на той же высоте: тот не должен
    // развернуться в его сторону.
    for (int i = 0; i < 90; ++i) update(1.0f / 120.0f, Input{});
    bool pistolNoTurn = !monsters.empty() && monsters.front().b.facing == 1;
    SDL_Log("pistolface: facing=%d ok=%d",
            monsters.empty() ? 0 : monsters.front().b.facing,
            pistolNoTurn ? 1 : 0);

    // Теперь Колян перед стрелком: замеряем паузу между выстрелами.
    // Колян стоит низко и неуязвим для пули, иначе смерть прервёт замер.
    bullets.clear();
    if (!monsters.empty()) {
        player.x = monsters.front().b.x + 60.0f;
        player.y = 510.0f;
        player.h = 2.0f;
        player.grounded = true;
        player.invuln = 0.0f;
        monsters.front().throwCd = 0.0f;
    }
    update(1.0f / 120.0f, Input{});
    bool firstShot = !bullets.empty();
    float firstCd = monsters.empty() ? 0.0f : monsters.front().throwCd;
    bullets.clear();
    bool earlyShot = false;
    float prevCd = monsters.empty() ? 0.0f : monsters.front().throwCd;
    for (int i = 0; i < 200; ++i) {   // 1.67 с — второй пули быть не должно
        update(1.0f / 120.0f, Input{});
        float cd = monsters.empty() ? 0.0f : monsters.front().throwCd;
        if (cd > prevCd + 0.5f) earlyShot = true;
        prevCd = cd;
    }
    bool onTimeShot = false;
    for (int i = 0; i < 100; ++i) {   // ещё 0.83 с — здесь выстрел уже обязан быть
        update(1.0f / 120.0f, Input{});
        float cd = monsters.empty() ? 0.0f : monsters.front().throwCd;
        if (cd > prevCd + 0.5f) onTimeShot = true;
        prevCd = cd;
    }
    bool pistolRateOk = firstShot && std::fabs(firstCd - 2.0f) < 0.02f &&
                        !earlyShot && onTimeShot;
    SDL_Log("pistolrate: first=%d cd=%.2f early=%d ontime=%d ok=%d",
            firstShot ? 1 : 0, firstCd, earlyShot ? 1 : 0,
            onTimeShot ? 1 : 0, pistolRateOk ? 1 : 0);

    // 2b3. Патруль братка с пистолетом — ровно на 10% медленнее пули.
    monsters.clear();
    bullets.clear();
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.grounded = true;
    player.invuln = 99.0f;
    {
        Monster m;
        m.type = 2;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = 96 * 16.0f;
        m.b.y = 482.0f + 4.0f;
        m.b.facing = 1;
        m.hp = m.maxHp = 3;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        m.throwCd = 99.0f;
        monsters.push_back(m);
    }
    for (int i = 0; i < 30; ++i) update(1.0f / 120.0f, Input{});
    float patrolX1 = monsters.empty() ? 0.0f : monsters.front().b.x;
    for (int i = 0; i < 60; ++i) update(1.0f / 120.0f, Input{});
    float patrolX2 = monsters.empty() ? patrolX1 : monsters.front().b.x;
    float patrolSpeed = std::fabs(patrolX2 - patrolX1) * 2.0f;
    bool pistolPatrolOk = !monsters.empty() &&
                          std::fabs(patrolSpeed - PISTOL_THUG_SPEED) < 2.0f &&
                          patrolSpeed < BULLET_SPEED;
    SDL_Log("pistolpatrol: speed=%.2f want=%.2f ok=%d", patrolSpeed,
            PISTOL_THUG_SPEED, pistolPatrolOk ? 1 : 0);
    monsters.clear();
    bullets.clear();

    // 2c. Доберман: есть на втором уровне, хитбокс занижен.
    resetWorld(1);
    state = ST_PLAY;
    bool dogOnMap = false;
    bool dogLowHitbox = false;
    for (const Monster& m : monsters) {
        if (m.type == 3) {
            dogOnMap = true;
            dogLowHitbox = (m.b.h <= 16.0f && m.b.w >= 20.0f);
        }
    }
    SDL_Log("doberman: onmap=%d low=%d", dogOnMap ? 1 : 0, dogLowHitbox ? 1 : 0);

    // 2d. Доберман кусает — Колян погибает именно от собаки.
    monsters.clear();
    bullets.clear();
    lives = START_LIVES;
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 50 * 16.0f + 3.0f;
    player.y = 32 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 0;
    snapCamera();
    {
        Monster d;
        d.type = 3;
        d.b.w = 24;
        d.b.h = 14;
        d.b.x = player.x + 40.0f;
        d.b.y = 32 * 16.0f - d.b.h;
        d.b.facing = -1;
        d.hp = d.maxHp = 2;
        d.homeX = d.b.x;
        d.homeY = d.b.y;
        monsters.push_back(d);
    }
    for (int i = 0; i < 300 && state == ST_PLAY; ++i)
        update(1.0f / 120.0f, Input{});
    bool dogKill = (state == ST_DYING && deathCause == DEATH_DOBERMAN);
    SDL_Log("dogkill: state=%d cause=%d ok=%d", state, deathCause,
            dogKill ? 1 : 0);

    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    bullets.clear();
    lives = START_LIVES;

    // 3. Подбор кубка на верхней галерее: +1000 очков.
    monsters.clear();
    bullets.clear();
    int beforeCups = cupsGot;
    int beforeScore = score;
    player.x = 10 * 16.0f + 2.0f;
    player.y = 98.0f;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (int i = 0; i < 12; ++i) {
        Input in;
        update(1.0f / 120.0f, in);
    }
    bool gotCup = (cupsGot == beforeCups + 1 &&
                   score == beforeScore + CUP_SCORE);
    SDL_Log("cup: got=%d total=%d score=%d", gotCup ? 1 : 0, cupsGot, score);

    // 3a. Чекпоинт — последний взятый кубок; без кубков — старт уровня.
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    lives = START_LIVES;
    bool startCheckpoint = (std::fabs(checkpoint.x - player.x) < 0.5f &&
                            std::fabs(checkpoint.y - player.y) < 0.5f);
    CupItem& firstCup = cups.front();
    int cupFloor = firstCup.ty + 1;
    while (cupFloor < lvl.h && !lvl.solid(firstCup.tx, cupFloor)) ++cupFloor;
    float cupPX = firstCup.tx * TILE + 3.0f;
    float cupPY = cupFloor * TILE - PLAYER_H;
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = cupPX;
    player.y = cupPY;
    player.facing = 1;
    player.grounded = true;
    checkPickups();
    bool cupCheckpoint = (cupsGot == 1 &&
                          std::fabs(checkpoint.x - cupPX) < 0.5f &&
                          std::fabs(checkpoint.y - cupPY) < 0.5f);
    player.invuln = 0;
    killPlayer(DEATH_SPIDER);
    deathTimer = DEATH_TIME;
    updateDeath(0.001f);
    bool cupRespawn = (state == ST_PLAY && lives == START_LIVES - 1 &&
                       std::fabs(player.x - cupPX) < 0.5f &&
                       std::fabs(player.y - cupPY) < 0.5f);
    bool cupCheckpointOk = startCheckpoint && cupCheckpoint && cupRespawn;
    SDL_Log("cupcheckpoint: start=%d set=%d respawn=%d ok=%d",
            startCheckpoint ? 1 : 0, cupCheckpoint ? 1 : 0,
            cupRespawn ? 1 : 0, cupCheckpointOk ? 1 : 0);

    // 3b. Очки за убийство: браток с битой 100, паук 200,
    //     браток с пистолетом 300, доберман 250.
    score = 0;
    size_t popupBefore = popups.size();
    {
        Monster z;
        z.type = 1;
        z.b.x = 200.0f;
        z.b.y = 400.0f;
        z.hp = 1;
        damageMonster(z, 5, 1.0f);
        Monster sp;
        sp.type = 0;
        sp.b.x = 220.0f;
        sp.b.y = 400.0f;
        sp.hp = 1;
        damageMonster(sp, 5, 1.0f);
        Monster th;
        th.type = 2;
        th.b.x = 240.0f;
        th.b.y = 400.0f;
        th.hp = 1;
        damageMonster(th, 5, 1.0f);
        Monster dg;
        dg.type = 3;
        dg.b.x = 260.0f;
        dg.b.y = 400.0f;
        dg.hp = 1;
        damageMonster(dg, 5, 1.0f);
    }
    bool killScore = (score == 100 + 200 + 300 + 250);
    bool popupOk = (popups.size() == popupBefore + 4 &&
                    popups[popupBefore].value == 100 &&
                    popups[popupBefore + 1].value == 200 &&
                    popups[popupBefore + 2].value == 300 &&
                    popups[popupBefore + 3].value == 250);
    SDL_Log("killscore: total=%d popups=%d ok=%d", score,
            static_cast<int>(popups.size()), (killScore && popupOk) ? 1 : 0);

    // 3c. Украшения и награды боссов: 200 / 400 / 600 / 5000 / 2500 очков.
    score = 0;
    jewelry.clear();
    for (int t = 0; t < 5; ++t) {
        Jewel jw;
        jw.x = player.x;
        jw.y = player.y;
        jw.type = t;
        jewelry.push_back(jw);
    }
    checkPickups();
    bool jewelScore = (score == 200 + 400 + 600 + DIAMOND_SCORE + GOLD_SCORE);
    bool jewelTaken = !jewelry.empty();
    for (const Jewel& jw : jewelry)
        if (!jw.taken) jewelTaken = false;
    jewelScore = jewelScore && jewelTaken;
    SDL_Log("jewel: score=%d left=%d ok=%d", score,
            static_cast<int>(jewelry.size()), jewelScore ? 1 : 0);

    // 3d. Всплывающие очки поднимаются и вовремя исчезают.
    size_t popupCount = popups.size();
    float popupY = popups.empty() ? 0.0f : popups.back().y;
    for (int i = 0; i < 10; ++i) updateScorePopups(1.0f / 120.0f);
    bool popupRise = (popups.size() == popupCount && !popups.empty() &&
                      popups.back().y < popupY - 1.0f);
    for (int i = 0; i < 200; ++i) updateScorePopups(1.0f / 120.0f);
    bool popupGone = popups.empty();
    SDL_Log("popup: rise=%d gone=%d", popupRise ? 1 : 0, popupGone ? 1 : 0);

    // 3e. Бонус жизни за каждые 10000 очков.
    score = 0;
    lives = START_LIVES;
    nextLifeScore = LIFE_BONUS_SCORE;
    checkLifeBonus();
    bool lifeNoEarly = (lives == START_LIVES);
    score = LIFE_BONUS_SCORE - 1;
    checkLifeBonus();
    lifeNoEarly = lifeNoEarly && (lives == START_LIVES);
    score = LIFE_BONUS_SCORE;
    checkLifeBonus();
    bool lifeFirst = (lives == START_LIVES + 1 &&
                      nextLifeScore == LIFE_BONUS_SCORE * 2 &&
                      !popups.empty() && popups.back().lifeBonus);
    score = LIFE_BONUS_SCORE * 3 + 500;
    checkLifeBonus();
    bool lifeMany = (lives == START_LIVES + 3 &&
                     nextLifeScore == LIFE_BONUS_SCORE * 4);
    bool lifeBonusOk = lifeNoEarly && lifeFirst && lifeMany;
    SDL_Log("lifebonus: lives=%d next=%d popup=%d ok=%d", lives,
            nextLifeScore, (!popups.empty() && popups.back().lifeBonus) ? 1 : 0,
            lifeBonusOk ? 1 : 0);
    score = 0;
    lives = START_LIVES;
    nextLifeScore = LIFE_BONUS_SCORE;
    popups.clear();

    // 4. Двойной прыжок: ровно один прыжок на нажатие, максимум два.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 3 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    for (int i = 0; i < 6; ++i) update(1.0f / 120.0f, Input{});
    bool oneJumpOnly = false;
    {
        Input in;
        in.spacePressed = true;
        in.jumpHeld = true;
        update(1.0f / 120.0f, in);
        oneJumpOnly = (player.airJumps == 1 && player.vy < 0.0f);
        // Повтор того же Input в следующем подшаге не должен тратить второй прыжок.
        update(1.0f / 120.0f, in);
        oneJumpOnly = oneJumpOnly && (player.airJumps == 1);
        if (!oneJumpOnly) SDL_Log("doublejump: duplicate edge consumed a jump");
    }
    for (int i = 0; i < 14; ++i) {
        Input in;
        in.jumpHeld = true;
        update(1.0f / 120.0f, in);
    }
    {
        Input in;
        in.spacePressed = true;
        in.jumpHeld = true;
        update(1.0f / 120.0f, in);
    }
    bool doubleJump = (player.airJumps == 0 && !player.grounded);
    SDL_Log("doublejump: edge=%d used=%d y=%.1f", oneJumpOnly ? 1 : 0,
            doubleJump ? 1 : 0, player.y);
    for (int i = 0; i < 160; ++i) update(1.0f / 120.0f, Input{});
    bool jumpReset = (player.grounded && player.airJumps == 1);
    SDL_Log("doublejump: reset=%d grounded=%d airJumps=%d", jumpReset ? 1 : 0,
            player.grounded ? 1 : 0, player.airJumps);

    // 4b. Удержание W не должно съедать отдельное нажатие пробела.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 3 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    for (int i = 0; i < 6; ++i) update(1.0f / 120.0f, Input{});
    {
        Input in;
        in.up = true;
        in.spacePressed = true;
        in.jumpHeld = true;
        update(1.0f / 120.0f, in);
    }
    {
        Input in;
        in.up = true;
        in.jumpHeld = true;
        update(1.0f / 120.0f, in);
    }
    {
        Input in;
        in.up = true;
        in.spacePressed = true;
        in.jumpHeld = true;
        update(1.0f / 120.0f, in);
    }
    bool spaceWhileHoldingW = (player.airJumps == 0 && !player.grounded);
    SDL_Log("doublejump: space_with_w=%d airJumps=%d",
            spaceWhileHoldingW ? 1 : 0, player.airJumps);

    // 5. Мгновенный выстрел дробовика по братку с битой.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 2.0f;
    snapCamera();
    monsters.clear();
    mag = MAG_SIZE;
    shootCd = 0;
    reloading = false;
    {
        Monster m;
        m.type = 1;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = player.x + 45.0f;
        m.b.y = player.y + 4.0f;
        m.b.facing = -1;
        m.hp = m.maxHp = 20;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        monsters.push_back(m);
    }
    {
        Input in;
        in.shootPressed = true;
        update(1.0f / 120.0f, in);
    }
    int hpAfter = monsters.empty() ? 0 : monsters.front().hp;
    bool shotOk = (mag == MAG_SIZE - 1 && hpAfter < 20);
    bool tracerOk = (static_cast<int>(tracers.size()) == PELLET_COUNT);
    bool recoilOk = (player.vx <= -RECOIL_KICK * 0.7f);
    SDL_Log("shot: mag=%d monsterHp=%d instant=%d tracers=%d recoil=%d",
            mag, hpAfter, shotOk ? 1 : 0, static_cast<int>(tracers.size()),
            recoilOk ? 1 : 0);
    for (int i = 0; i < 40; ++i) update(1.0f / 120.0f, Input{});

    // 5b. Взгляд вверх/вниз стрелками вне лестницы.
    {
        Input in;
        in.lookUp = true;
        update(1.0f / 120.0f, in);
    }
    bool lookUpOk = (player.lookY == -1);
    {
        Input in;
        in.lookDown = true;
        update(1.0f / 120.0f, in);
    }
    bool lookDownOk = (player.lookY == 1);
    update(1.0f / 120.0f, Input{});
    bool lookForward = (player.lookY == 0);
    SDL_Log("look: up=%d down=%d forward=%d", lookUpOk ? 1 : 0,
            lookDownOk ? 1 : 0, lookForward ? 1 : 0);

    // 5c. Диагональный выстрел вверх: браток висит над лучом.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 2.0f;
    player.vx = 0;
    monsters.clear();
    mag = MAG_SIZE;
    shootCd = 0;
    reloading = false;
    {
        Monster m;
        m.type = 1;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = player.x + 45.0f;
        m.b.y = player.y - 20.0f;
        m.b.facing = -1;
        m.hp = m.maxHp = 20;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        monsters.push_back(m);
    }
    {
        Input in;
        in.lookUp = true;
        in.shootPressed = true;
        update(1.0f / 120.0f, in);
    }
    int hpUp = monsters.empty() ? 0 : monsters.front().hp;
    bool diagUpOk = (mag == MAG_SIZE - 1 && hpUp < 20);
    bool recoilUpOk = (std::fabs(player.vx) < 5.0f);
    SDL_Log("diag-up: mag=%d monsterHp=%d recoil=%d ok=%d", mag, hpUp,
            recoilUpOk ? 1 : 0, diagUpOk ? 1 : 0);

    // 5d. Диагональный выстрел вниз из главного зала.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 150.0f;
    player.facing = 1;
    player.grounded = false;
    player.invuln = 2.0f;
    monsters.clear();
    mag = MAG_SIZE;
    shootCd = 0;
    reloading = false;
    {
        Monster m;
        m.type = 1;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = player.x + 50.0f;
        m.b.y = player.y + 30.0f;
        m.b.facing = -1;
        m.hp = m.maxHp = 20;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        monsters.push_back(m);
    }
    {
        Input in;
        in.lookDown = true;
        update(1.0f / 120.0f, in);
    }
    player.vx = 0;
    fireShot(Input{});
    int hpDown = monsters.empty() ? 0 : monsters.front().hp;
    bool diagDownOk = (mag == MAG_SIZE - 1 && hpDown < 20);
    bool recoilDownOk = (std::fabs(player.vx) < 0.1f);
    SDL_Log("diag-down: mag=%d monsterHp=%d recoil=%d ok=%d", mag, hpDown,
            recoilDownOk ? 1 : 0, diagDownOk ? 1 : 0);

    // 5e. В прыжке стрелять нельзя.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 150.0f;
    player.facing = 1;
    player.grounded = false;
    player.invuln = 2.0f;
    monsters.clear();
    mag = MAG_SIZE;
    shootCd = 0;
    reloading = false;
    {
        Input in;
        in.shootPressed = true;
        update(1.0f / 120.0f, in);
    }
    bool noAirShot = (mag == MAG_SIZE);
    SDL_Log("airshot: mag=%d blocked=%d", mag, noAirShot ? 1 : 0);

    // 6. Перезарядка на месте.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 2.0f;
    monsters.clear();
    mag = 1;
    shootCd = 0;
    reloading = false;
    {
        Input in;
        in.shootPressed = true;
        update(1.0f / 120.0f, in);
    }
    // Первую секунду неподвижности перезарядка ещё не начинается.
    for (int i = 0; i < 100; ++i) update(1.0f / 120.0f, Input{});
    bool reloadWaitHeld = !reloading;
    for (int i = 0; i < 40; ++i) update(1.0f / 120.0f, Input{});
    bool reloadStarted = reloading;
    for (int i = 0; i < 300; ++i) update(1.0f / 120.0f, Input{});
    bool reloadOk = (mag == MAG_SIZE && !reloading &&
                     std::fabs(reloadDuration - RELOAD_FULL) < 0.01f);
    SDL_Log("reload: wait1s=%d started=%d mag=%d dur=%.2f ok=%d",
            reloadWaitHeld ? 1 : 0, reloadStarted ? 1 : 0, mag, reloadDuration,
            reloadOk ? 1 : 0);

    // 6b. Перезарядка пропорциональна недостающим патронам и блокирует движение.
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    player.invuln = 2.0f;
    monsters.clear();
    mag = 4;
    shootCd = 0;
    reloading = false;
    reloadTimer = 0;
    reloadDuration = 0;
    standStill = RELOAD_WAIT;
    update(1.0f / 120.0f, Input{});
    bool reloadProportional = reloading &&
                              std::fabs(reloadDuration - 1.0f) < 0.01f &&
                              std::fabs(reloadTimer - 1.0f) < 0.02f;
    float lockX = player.x;
    for (int i = 0; i < 30; ++i) {
        Input in;
        in.right = true;
        update(1.0f / 120.0f, in);
    }
    bool reloadLocked = std::fabs(player.x - lockX) < 0.5f;
    for (int i = 0; i < 150; ++i) update(1.0f / 120.0f, Input{});
    bool reloadDone = (mag == MAG_SIZE && !reloading);
    SDL_Log("reload4: dur=%.2f proportional=%d locked=%d done=%d",
            reloadDuration, reloadProportional ? 1 : 0, reloadLocked ? 1 : 0,
            reloadDone ? 1 : 0);

    // 7. Смерть от братка с битой, три жизни и экран поражения.
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    lives = START_LIVES;
    checkpoint = RectF{player.x, player.y, player.w, player.h};
    player.invuln = 0;
    {
        Monster m;
        m.type = 1;
        m.b.w = 14;
        m.b.h = 26;
        m.b.x = player.x - 2.0f;
        m.b.y = player.y + 4.0f;
        m.b.facing = 1;
        m.hp = m.maxHp = 4;
        m.homeX = m.b.x;
        m.homeY = m.b.y;
        monsters.push_back(m);
    }
    update(1.0f / 120.0f, Input{});
    bool dying = (state == ST_DYING && lives == START_LIVES - 1 &&
                  deathCause == DEATH_BAT);
    SDL_Log("death: state=%d lives=%d cause=%d", state, lives, deathCause);

    monsters.clear();
    for (int i = 0; i < 400; ++i) update(1.0f / 120.0f, Input{});
    bool respawned = (state == ST_PLAY && lives == START_LIVES - 1);
    SDL_Log("respawn: state=%d lives=%d", state, lives);

    for (int round = 0; round < 2; ++round) {
        state = ST_PLAY;
        player.invuln = 0;
        killPlayer(DEATH_SPIDER);
        for (int i = 0; i < 400; ++i) update(1.0f / 120.0f, Input{});
    }
    bool gameOver = (state == ST_GAMEOVER && lives == 0);
    SDL_Log("gameover: state=%d lives=%d", state, lives);

    // 8. Переход на второй уровень: сначала два слайда, затем сам уровень.
    resetWorld(0);
    monsters.clear();
    for (CupItem& c : cups) {
        c.taken = true;
        lvl.rows[c.ty][c.tx] = '.';
    }
    cupsGot = static_cast<int>(cups.size());
    player.x = 2496.0f;
    player.y = 42 * 16.0f - PLAYER_H;   // дверь теперь в подвале, на полу row 42
    player.vx = player.vy = 0;
    player.grounded = true;
    player.facing = 1;
    for (int i = 0; i < 200; ++i) update(1.0f / 120.0f, Input{});
    bool slideShown = (state == ST_SLIDE && levelIndex == 0 &&
                       static_cast<int>(slideTexts.size()) == 2);

    // Первый слайд: подтверждение перелистывает ко второму.
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool slideSecond = (state == ST_SLIDE && slideIndex == 1);

    // Второй слайд: подтверждение загружает второй уровень.
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool level2 = (levelIndex == 1 && state == ST_PLAY);
    bool slidesOk = slideShown && slideSecond && level2;
    SDL_Log("slides: shown=%d second=%d level=%d state=%d ok=%d",
            slideShown ? 1 : 0, slideSecond ? 1 : 0, levelIndex, state,
            slidesOk ? 1 : 0);

    // Технический этаж: аварийные лампы и стремянки на своих местах.
    int techLamps = 0, techLadders = 0;
    for (const Decor& d : decor) {
        if (d.type == DEC_EMERGENCY) ++techLamps;
        if (d.type == DEC_STEPLADDER) ++techLadders;
    }
    bool techDecorOk = (techLamps >= 4 && techLadders >= 2);
    SDL_Log("techdecor: lamps=%d ladders=%d ok=%d", techLamps, techLadders,
            techDecorOk ? 1 : 0);

    if (level2) {
        monsters.clear();
        for (CupItem& c : cups) {
            c.taken = true;
            lvl.rows[c.ty][c.tx] = '.';
        }
        cupsGot = static_cast<int>(cups.size());
        player.x = 2496.0f;
        player.y = 482.0f;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.facing = 1;
        for (int i = 0; i < 200; ++i) update(1.0f / 120.0f, Input{});
    }

    // Слайд после технического этажа: стена с надписью «ЛЁХА БЫЛ ЗДЕСЬ».
    bool wallSlide = (state == ST_SLIDE && levelIndex == 1 && slideWallScene &&
                      static_cast<int>(slideTexts.size()) == 1);
    if (wallSlide) {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    SDL_Log("slide3: shown=%d wall=%d level=%d state=%d ok=%d",
            wallSlide ? 1 : 0, wallSlide ? 1 : 0, levelIndex, state,
            (wallSlide && levelIndex == 2 && state == ST_PLAY) ? 1 : 0);

    // Второй лифт ведёт в длинный одноэтажный вестибюль.
    bool level3 = (levelIndex == 2 && state == ST_PLAY);
    int bats3 = 0, dogs3 = 0, pistols3 = 0, pistolsNearDoor = 0;
    for (const Monster& m : monsters) {
        if (m.type == 1) ++bats3;
        if (m.type == 3) ++dogs3;
        if (m.type == 2) {
            ++pistols3;
            if (m.b.x > door.x - 200.0f) ++pistolsNearDoor;
        }
    }
    int highPlats = 0, pitTiles = 0, highCups = 0, highJewels = 0;
    for (int ty = 0; ty < lvl.h; ++ty)
        for (int tx = 0; tx < lvl.w; ++tx) {
            char c = lvl.at(tx, ty);
            if (c == 'S' && ty < lvl.h - 6) ++highPlats;
            if (c == '.' && ty == lvl.h - 6) ++pitTiles;
        }
    for (const CupItem& c : cups)
        if (c.ty <= lvl.h - 8) ++highCups;
    for (const Jewel& jw : jewelry)
        if (jw.y < (lvl.h - 7) * TILE) ++highJewels;
    bool singleFloor = (lvl.h == 22);
    bool lobbyOk = singleFloor && lvl.w >= 220 && highPlats >= 12 &&
                   pitTiles >= 12 && bats3 >= 3 && dogs3 >= 2 &&
                   pistols3 == 1 && pistolsNearDoor == 1;
    bool lobbyBonuses = (highCups >= 2 && highJewels >= 2);
    SDL_Log("lobby: h=%d w=%d plats=%d pits=%d bat=%d dog=%d gun=%d/%d "
            "highcup=%d highjewel=%d ok=%d",
            lvl.h, lvl.w, highPlats, pitTiles, bats3, dogs3, pistols3,
            pistolsNearDoor, highCups, highJewels,
            (lobbyOk && lobbyBonuses) ? 1 : 0);

    // Пропасть: падение отнимает жизнь и возвращает на чекпоинт.
    bool fallDies = false, fallRespawns = false;
    if (level3) {
        lives = START_LIVES;
        int livesBefore = lives;
        player.x = 50 * 16.0f + 3.0f;
        player.y = (lvl.h - 8) * 16.0f;
        player.vx = player.vy = 0;
        player.grounded = false;
        player.invuln = 0;
        for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
        fallDies = (state == ST_DYING && deathCause == DEATH_FALL &&
                    lives == livesBefore - 1);
        for (int i = 0; i < 400; ++i) update(1.0f / 120.0f, Input{});
        fallRespawns = (state == ST_PLAY &&
                        std::fabs(player.x - checkpoint.x) < 1.0f);
        SDL_Log("fall: dies=%d respawn=%d cause=%d lives=%d ok=%d",
                fallDies ? 1 : 0, fallRespawns ? 1 : 0, deathCause, lives,
                (fallDies && fallRespawns) ? 1 : 0);
    }

    // Кубки вестибюля собраны — дверь на другом конце зала открывается,
    // показывает слайд про джип и ведёт на ночную парковку с боссом.
    if (level3) {
        monsters.clear();
        for (CupItem& c : cups) {
            c.taken = true;
            lvl.rows[c.ty][c.tx] = '.';
        }
        cupsGot = static_cast<int>(cups.size());
        player.x = door.x + 8.0f;
        player.y = door.y + door.h - PLAYER_H;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.facing = 1;
        player.invuln = 2.0f;
        for (int i = 0; i < 200; ++i) update(1.0f / 120.0f, Input{});
    }
    bool parkingSlide = (state == ST_SLIDE && levelIndex == 2 &&
                         static_cast<int>(slideTexts.size()) == 1 &&
                         slideTexts[0] == "ТАЧКА ЛЁХИНОГО ВОДИЛЫ НА ПАРКОВКЕ");
    if (parkingSlide) {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    SDL_Log("parkingslide: shown=%d level=%d state=%d ok=%d",
            parkingSlide ? 1 : 0, levelIndex, state, parkingSlide ? 1 : 0);

    bool level4 = (levelIndex == 3 && state == ST_PLAY);
    bool parkingSize = (lvl.w == 40 && lvl.h == 19);
    bool parkingBare = cups.empty();
    bool jeepDoor = (std::fabs(door.x - JEEP_X) < 0.1f &&
                     std::fabs(door.y - (17 * TILE - JEEP_DOOR_H)) < 0.1f &&
                     std::fabs(door.w - JEEP_W) < 0.1f &&
                     std::fabs(door.h - JEEP_DOOR_H) < 0.1f);
    int bossCount = 0;
    bool bossSize = false, bossHpOk = false, bossNearJeep = false;
    bool bossStandsOnFloor = false, bossFacesPlayer = false;
    for (const Monster& m : monsters) {
        if (m.type != 4) continue;
        ++bossCount;
        bossSize = (std::fabs(m.b.w - BOSS_W) < 0.1f &&
                    std::fabs(m.b.h - BOSS_H) < 0.1f);
        bossHpOk = (m.hp == BOSS_HP && m.maxHp == BOSS_HP);
        // Джип нарисован примерно на x=396..474, босс стоит вплотную слева.
        bossNearJeep = (m.b.x >= 280.0f && m.b.x + m.b.w <= 400.0f);
        bossStandsOnFloor = (std::fabs((m.b.y + m.b.h) - 17 * TILE) < 1.0f);
        bossFacesPlayer = (m.b.facing == -1);
    }
    int parkingPanels = 0, parkingPlatforms = 0;
    for (int ty = 0; ty < lvl.h; ++ty)
        for (int tx = 0; tx < lvl.w; ++tx) {
            if (lvl.at(tx, ty) == 't' && ty >= lvl.h - 4) ++parkingPanels;
            if (lvl.at(tx, ty) == 'S') ++parkingPlatforms;
        }
    bool bossOnMap = (level4 && parkingSize && parkingBare && bossCount == 1 &&
                      bossSize && bossHpOk && bossNearJeep &&
                      bossStandsOnFloor && bossFacesPlayer && jeepDoor &&
                      parkingPanels == 8 && parkingPlatforms == 18);
    SDL_Log("parking: level=%d size=%dx%d boss=%d %dx%d hp=%d/%d nearjeep=%d "
            "floor=%d face=%d panels=%d plats=%d jeep=%d ok=%d",
            levelIndex, lvl.w, lvl.h, bossCount,
            bossCount ? static_cast<int>(monsters.back().b.w) : 0,
            bossCount ? static_cast<int>(monsters.back().b.h) : 0,
            bossCount ? monsters.back().hp : 0,
            bossCount ? monsters.back().maxHp : 0,
            bossNearJeep ? 1 : 0, bossStandsOnFloor ? 1 : 0,
            bossFacesPlayer ? 1 : 0, parkingPanels, parkingPlatforms,
            jeepDoor ? 1 : 0, bossOnMap ? 1 : 0);

    // Пока босс жив, джип-дверь не открывается.
    bool jeepLocked = false;
    if (level4) {
        player.x = door.x + 20.0f;
        player.y = door.y + door.h - PLAYER_H;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.invuln = 5.0f;
        for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
        jeepLocked = (state == ST_PLAY && !bossDefeated);
        SDL_Log("jeep: locked=%d state=%d boss=%d ok=%d",
                jeepLocked ? 1 : 0, state, bossDefeated ? 1 : 0,
                jeepLocked ? 1 : 0);
    }

    // Низкая площадка S держит Коляна: прыжок с неё — часть маршрута.
    bool platformLand = false;
    {
        resetWorld(3);
        state = ST_PLAY;
        monsters.clear();
        player = Body{};
        player.w = 10;
        player.h = PLAYER_H;
        player.x = 4 * 16.0f + 3.0f;   // над площадкой row 15, cols 3-5
        player.y = 12 * 16.0f;
        player.vx = player.vy = 0;
        player.invuln = 2.0f;
        for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
        platformLand = (player.grounded &&
                        std::fabs((player.y + player.h) - 15 * 16.0f) < 1.0f);
        SDL_Log("platform: feet=%.1f grounded=%d ok=%d",
                player.y + player.h, player.grounded ? 1 : 0,
                platformLand ? 1 : 0);
    }

    // Босс упирается в бетонный блок и в правую стену — и разворачивается.
    resetWorld(3);
    state = ST_PLAY;
    bool bossPanelTurn = false, bossWallTurn = false, bossSpeedOk = false;
    int bossIdx = -1;
    for (size_t i = 0; i < monsters.size(); ++i)
        if (monsters[i].type == 4) { bossIdx = static_cast<int>(i); break; }
    if (bossIdx >= 0) {
        player.x = 4 * 16.0f + 3.0f;
        player.y = 17 * 16.0f - PLAYER_H;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.invuln = 5.0f;
        Monster& bm = monsters[bossIdx];

        bm.b.x = 400.0f;             // чистый участок до правой стены
        bm.b.y = 17 * 16.0f - BOSS_H;
        bm.b.vx = BOSS_SPEED;
        bm.b.facing = 1;
        float speedX0 = bm.b.x;
        for (int i = 0; i < 120; ++i) updateMonsters(1.0f / 120.0f);
        bossSpeedOk = (std::fabs((bm.b.x - speedX0) - BOSS_SPEED) < 4.0f);

        bm.b.x = 242.0f;             // вплотную к правому краю блока (240)
        bm.b.y = 17 * 16.0f - BOSS_H;
        bm.b.vx = -BOSS_SPEED;
        bm.b.facing = -1;
        bool panelTurned = false;
        float panelTurnX = 0.0f;
        for (int i = 0; i < 240 && !panelTurned; ++i) {
            updateMonsters(1.0f / 120.0f);
            if (bm.b.facing == 1) {
                panelTurned = true;
                panelTurnX = bm.b.x;
            }
        }
        bossPanelTurn = (panelTurned && panelTurnX >= 238.0f &&
                         panelTurnX <= 243.0f);

        bm.b.x = 520.0f;             // недалеко от правой стены (624)
        bm.b.y = 17 * 16.0f - BOSS_H;
        bm.b.vx = BOSS_SPEED;
        bm.b.facing = 1;
        bool wallTurned = false;
        float wallTurnX = 0.0f;
        for (int i = 0; i < 300 && !wallTurned; ++i) {
            updateMonsters(1.0f / 120.0f);
            if (bm.b.facing == -1) {
                wallTurned = true;
                wallTurnX = bm.b.x;
            }
        }
        bossWallTurn = (wallTurned && wallTurnX >= 588.0f);
    }
    SDL_Log("bossturn: speed=%d panel=%d wall=%d x=%.0f",
            bossSpeedOk ? 1 : 0, bossPanelTurn ? 1 : 0,
            bossWallTurn ? 1 : 0,
            bossIdx >= 0 ? monsters[bossIdx].b.x : -1.0f);

    // Босс бросает гранату, а её взрыв убивает Коляна.
    bool grenadeThrown = false, grenadeKill = false;
    {
        resetWorld(3);
        state = ST_PLAY;
        lives = START_LIVES;
        player.x = 4 * 16.0f + 3.0f;
        player.y = 17 * 16.0f - PLAYER_H;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.invuln = 0;
        int gi = -1;
        for (size_t i = 0; i < monsters.size(); ++i)
            if (monsters[i].type == 4) { gi = static_cast<int>(i); break; }
        if (gi >= 0) {
            monsters[gi].throwCd = 0.0f;
            updateMonsters(1.0f / 120.0f);
            grenadeThrown = !grenades.empty();
        }
        if (grenadeThrown) {
            Grenade& g = grenades.front();
            g.x = player.x + player.w * 0.5f;
            g.y = player.y + player.h * 0.5f;
            g.fuse = 0.0f;
            updateGrenades(1.0f / 120.0f);
            grenadeKill = (state == ST_DYING &&
                           deathCause == DEATH_GRENADE);
        }
    }
    SDL_Log("grenade: thrown=%d kill=%d cause=%d ok=%d",
            grenadeThrown ? 1 : 0, grenadeKill ? 1 : 0, deathCause,
            (grenadeThrown && grenadeKill) ? 1 : 0);

    // Гигант убивает касанием: отдельная причина смерти.
    resetWorld(3);
    state = ST_PLAY;
    lives = START_LIVES;
    player.x = 22 * 16.0f + 4.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.vx = player.vy = 0;
    player.grounded = true;
    player.invuln = 0;
    update(1.0f / 120.0f, Input{});
    bool bossContact = (state == ST_DYING && deathCause == DEATH_BOSS &&
                        lives == START_LIVES - 1);
    SDL_Log("bosscontact: state=%d cause=%d lives=%d ok=%d",
            state, deathCause, lives, bossContact ? 1 : 0);

    // 70 дробин = 10 залпов по 7; 69-я ещё не убивает.
    resetWorld(3);
    state = ST_PLAY;
    bool bossPellets = false, bossGold = false, jeepSlide = false, firstSlideDismissed = false;
    bool sawmillLoaded = false, sawmillSize = false, sawmillCups = false;
    bool sawmillDoor = false, sawmillSpawn = false, sawmillToStation = false;
    bool sawmillTwoFloors = false, grenadierStill = false;
    bool grenadierThrows = false;
    bool stationLoaded = false, stationSize = false, stationTwoFloors = false;
    bool stationPits = false, stationStairs = false, stationStumps = false;
    bool stationMonstersOk = false, stationScaling = false;
    bool stationUnderPitClear = false, stationNoLaddersOrTraps = false;
    bool stationSuitcaseSpawn = false, stationSuitcaseKill = false;
    bool stationSuitcaseFixed = false;
    bool stationFallKill = false, stationToMansion = false;
    bool mansionLoaded = false, mansionSize = false, mansionFloors = false;
    bool mansionStairs = false, mansionCups = false, mansionDoor = false;
    bool mansionSpawn = false, mansionMonstersOk = false;
    bool mansionSpidersEveryFloor = false, mansionSuitcase = false;
    bool mansionScaling = false, mansionToRoof = false;
    bool roofLoaded = false, roofSize = false, roofBoss = false;
    bool roofBossStats = false, roofPlatforms = false;
    bool roofDoorLocked = false, roofGrenade4 = false;
    bool roofBossBreaks = false, roofDiamonds = false;
    bool roofMask = false, roofSlide = false;
    bool roofWave2 = false, roofWave3 = false;
    bool roofLexa = false, roofLexaDown = false, roofLexaNoResize = false;
    bool roofCaseLocked = false, roofCaseCutscene = false, roofCaseSlide = false;
    bool roofFinalWin = false;
    int stationPitTiles = 0, stationMonsterCount = 0;
    int stationStairTiles = 0, stationStumpTiles = 0;
    int stationW = 0, stationH = 0;
    int mansionMonsterCount = 0, mansionStairTiles = 0;
    int mansionW = 0, mansionH = 0;
    int roofW = 0, roofH = 0, roofBossCount = 0, roofPlatformTiles = 0;
    float mansionSpawnX = 0, mansionSpawnY = 0;
    int sawmillSlideState = 0;
    int sawmillMonsters = 0, sawmillSpiders = 0, sawmillGrenadiers = 0;
    int sawmillLadders = 0, sawmillStairTiles = 0;
    float sawmillSpawnX = 0, sawmillSpawnY = 0;
    int sawmillW = 0, sawmillH = 0;
    int bossIdx2 = -1;
    for (size_t i = 0; i < monsters.size(); ++i)
        if (monsters[i].type == 4) { bossIdx2 = static_cast<int>(i); break; }
    bool bossMath = (BOSS_HP == PELLET_COUNT * 10);
    if (bossIdx2 >= 0) {
        Monster& bm = monsters[bossIdx2];
        int scoreBefore = score;
        for (int i = 0; i < BOSS_HP - 1; ++i) damageMonster(bm, 1, 1.0f);
        bool aliveAtOne = (!bm.dead && bm.hp == 1);
        damageMonster(bm, 1, 1.0f);
        bossPellets = (aliveAtOne && bm.dead && bossDefeated &&
                       score == scoreBefore + BOSS_SCORE);
        // Из босса парковки выпадают пять золотых слитков по 2500,
        // а не бриллианты: они остаются только на крыше.
        int goldCount = 0, goldSum = 0;
        bool noDiamonds = true;
        for (const Jewel& jw : jewelry) {
            if (jw.type == 4) {
                ++goldCount;
                goldSum += JEWEL_SCORE[jw.type];
            } else if (jw.type == 3) {
                noDiamonds = false;
            }
        }
        bossGold = (goldCount == GOLD_DROPS &&
                    goldSum == GOLD_DROPS * GOLD_SCORE && noDiamonds);
        // После смерти босса победа не включается сама: нужно дойти до джипа.
        bool noAutoWin = (state == ST_PLAY);
        player.x = door.x + 8.0f;
        player.y = door.y + door.h - PLAYER_H;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.invuln = 2.0f;
        for (int i = 0; i < 240; ++i) update(1.0f / 120.0f, Input{});
        // Джип показывает два слайда про записку и Лёху, затем грузит лесопилку.
        jeepSlide = (noAutoWin && state == ST_SLIDE && levelIndex == 3 &&
                     static_cast<int>(slideTexts.size()) == 2 &&
                     slideTexts[0] ==
                         "В БАРДАЧКЕ ЛЕЖИТ ЗАПИСКА С АДРЕСОМ ЛЕСОПИЛКИ" &&
                     slideTexts[1] ==
                         "ТЕПЕРЬ ТО ТЫ ЗА ВСЁ ОТВЕТИШЬ, АЛЕКСЕЙ!");
        Input confirm;
        confirm.confirm = true;
        update(1.0f / 120.0f, confirm);
        firstSlideDismissed = (state == ST_SLIDE && slideIndex == 1);
        update(1.0f / 120.0f, confirm);
        sawmillLoaded = (firstSlideDismissed && state == ST_PLAY &&
                         levelIndex == 4);
        if (sawmillLoaded) {
            sawmillW = lvl.w;
            sawmillH = lvl.h;
            sawmillSize = (lvl.w == 100 && lvl.h == 22);
            // Кубки читаются сверху вниз: (63,6), (25,7), (44,13).
            sawmillCups = (static_cast<int>(cups.size()) == 3 &&
                           cups[0].tx == 63 && cups[0].ty == 6 &&
                           cups[1].tx == 25 && cups[1].ty == 7 &&
                           cups[2].tx == 44 && cups[2].ty == 13);
            sawmillDoor = (std::fabs(door.x - 96 * TILE) < 0.1f &&
                           std::fabs(door.y - 8 * TILE) < 0.1f &&
                           std::fabs(door.w - 2 * TILE) < 0.1f &&
                           std::fabs(door.h - 3 * TILE) < 0.1f);
            sawmillSpawnX = player.x;
            sawmillSpawnY = player.y;
            sawmillSpawn = (std::fabs(player.x - (3 * TILE + 3.0f)) < 0.1f &&
                            std::fabs(player.y - (19 * TILE + TILE -
                                                  PLAYER_H)) < 0.1f);
            sawmillMonsters = static_cast<int>(monsters.size());

            // На лесопилке два этажа и ступени-зигзаги, как в первых уровнях:
            // ни одной лестницы `L` не осталось.
            sawmillTwoFloors = (lvl.at(50, 11) == '=' &&
                                lvl.at(50, 20) == '=' &&
                                lvl.at(18, 10) == 'S' &&
                                lvl.at(81, 10) == 'S' &&
                                lvl.at(18, 18) == 'S' &&
                                lvl.at(81, 18) == 'S');
            for (int ty = 0; ty < lvl.h; ++ty)
                for (int tx = 0; tx < lvl.w; ++tx) {
                    if (lvl.at(tx, ty) == 'L') ++sawmillLadders;
                    if (lvl.at(tx, ty) == 'S' && ty % 2 == 0 &&
                        ((tx >= 17 && tx <= 20) ||
                         (tx >= 80 && tx <= 84)))
                        ++sawmillStairTiles;
                }
            for (const Monster& m : monsters) {
                if (m.type == 0) ++sawmillSpiders;
                if (m.type == 5) ++sawmillGrenadiers;
            }

            // Метатель гранат стоит на месте, но бросает, когда Колян рядом.
            int shooterIdx = -1;
            for (size_t i = 0; i < monsters.size(); ++i) {
                if (monsters[i].type != 5) continue;
                if (shooterIdx < 0 ||
                    monsters[i].b.y > monsters[shooterIdx].b.y)
                    shooterIdx = static_cast<int>(i);
            }
            if (shooterIdx >= 0) {
                Monster& gm = monsters[shooterIdx];
                player.x = gm.b.x + 48.0f;
                player.y = 20 * TILE - PLAYER_H;
                player.vx = player.vy = 0;
                player.grounded = true;
                player.invuln = 5.0f;
                for (int i = 0; i < 30; ++i) update(1.0f / 120.0f, Input{});
                float gx = gm.b.x, gy = gm.b.y;
                grenades.clear();
                gm.throwCd = 0.0f;
                player.invuln = 0.0f;
                update(1.0f / 120.0f, Input{});
                grenadierStill = (std::fabs(gm.b.x - gx) < 0.01f &&
                                  std::fabs(gm.b.y - gy) < 0.01f);
                grenadierThrows = !grenades.empty();
                grenades.clear();
                player.invuln = 5.0f;
            }

            // Собранные кубки открывают дверь в конце цеха — за ней вокзал.
            for (CupItem& c : cups) {
                c.taken = true;
                lvl.rows[c.ty][c.tx] = '.';
            }
            cupsGot = static_cast<int>(cups.size());
            player.x = door.x + 8.0f;
            player.y = door.y + door.h - PLAYER_H;
            player.vx = player.vy = 0;
            player.grounded = true;
            player.invuln = 5.0f;
            for (int i = 0; i < 240; ++i) update(1.0f / 120.0f, Input{});
            sawmillToStation =
                (state == ST_SLIDE && levelIndex == 4 &&
                 static_cast<int>(slideTexts.size()) == 2 &&
                 slideTexts[0] ==
                     "НА ЛЕСОПИЛКЕ НАШЛАСЬ СТАРАЯ КВИТАНЦИЯ НА ПОЕЗД" &&
                 slideTexts[1] == "ЛЁХА ЖДЁТ НА ЗАБРОШЕННОМ ВОКЗАЛЕ");
            sawmillSlideState = state;
            if (sawmillToStation) {
                Input confirm;
                confirm.confirm = true;
                update(1.0f / 120.0f, confirm);
                update(1.0f / 120.0f, confirm);
                stationLoaded = (state == ST_PLAY && levelIndex == 5);
            }

            if (stationLoaded) {
                stationW = lvl.w;
                stationH = lvl.h;
                stationSize = (lvl.w == 150 && lvl.h == 24);
                stationTwoFloors =
                    (lvl.at(50, 9) == '=' && lvl.at(50, 19) == '=');
                int badStationTiles = 0;
                for (int ty = 0; ty < lvl.h; ++ty)
                    for (int tx = 0; tx < lvl.w; ++tx) {
                        char c = lvl.at(tx, ty);
                        if (c == '^' || c == 'L') ++badStationTiles;
                        if (c == '.' && ty == 19) ++stationPitTiles;
                        if (c == 'u') ++stationStumpTiles;
                        if (c == 'S' && ty % 2 == 0 &&
                            ((tx >= 17 && tx <= 21) ||
                             (tx >= 117 && tx <= 121)))
                            ++stationStairTiles;
                    }
                stationNoLaddersOrTraps = (badStationTiles == 0);
                stationPits = (stationPitTiles >= 10);
                stationStairs = (stationStairTiles == 24);
                stationStumps = (stationStumpTiles == 8);

                stationMonsterCount = static_cast<int>(monsters.size());
                stationMonstersOk = (stationMonsterCount == 10);
                stationScaling = stationMonstersOk;
                for (const Monster& m : monsters) {
                    int baseHp = (m.type == 0) ? 3
                               : (m.type == 1) ? 4
                               : (m.type == 2) ? 3
                               : (m.type == 3) ? 2
                               : (m.type == 4) ? BOSS_HP : 3;
                    float baseW = (m.type == 0) ? 16.0f
                                : (m.type == 3) ? 24.0f
                                : (m.type == 4) ? BOSS_W : 14.0f;
                    float baseH = (m.type == 0) ? 18.0f
                                : (m.type == 3) ? 14.0f
                                : (m.type == 4) ? BOSS_H : 26.0f;
                    int wantHp = std::max(
                        1, static_cast<int>(std::lround(baseHp * 1.75f)));
                    if (m.hp != wantHp || m.maxHp != wantHp ||
                        std::fabs(m.b.w - baseW * 1.15f) > 0.01f ||
                        std::fabs(m.b.h - baseH * 1.15f) > 0.01f)
                        stationScaling = false;
                }

                // Под провалами в путях не должно быть ни монстров, ни наград.
                stationUnderPitClear = true;
                for (const Monster& m : monsters)
                    if (m.b.y + m.b.h * 0.5f >= 19 * TILE)
                        stationUnderPitClear = false;
                for (const Jewel& jw : jewelry)
                    if (jw.y >= 19 * TILE) stationUnderPitClear = false;

                // Раз в четыре секунды с потолка падает чемодан.
                resetWorld(5);
                state = ST_PLAY;
                monsters.clear();
                suitcases.clear();
                player = Body{};
                player.w = 10;
                player.h = PLAYER_H;
                player.facing = 1;
                player.x = 60 * 16.0f + 3.0f;
                player.y = 9 * 16.0f - PLAYER_H;
                player.vx = player.vy = 0;
                player.grounded = true;
                player.invuln = 10.0f;
                float firstSuitcaseX = -1.0f;
                for (int i = 0; i < 490; ++i) {
                    update(1.0f / 120.0f, Input{});
                    if (!suitcases.empty()) {
                        stationSuitcaseSpawn = true;
                        if (firstSuitcaseX < 0.0f)
                            firstSuitcaseX = suitcases[0].x;
                    }
                }
                // Чемодан падает в заранее заданной точке (первая — тайл 26),
                // а не над Коляном на тайле 60.
                stationSuitcaseFixed =
                    (std::fabs(firstSuitcaseX - (26 * 16.0f + 1.5f)) < 0.5f);

                // Без неуязвимости тот же чемодан убивает при касании:
                // встаём прямо под первую точку падения.
                resetWorld(5);
                state = ST_PLAY;
                monsters.clear();
                suitcases.clear();
                player = Body{};
                player.w = 10;
                player.h = PLAYER_H;
                player.facing = 1;
                player.x = 26 * 16.0f + 3.0f;
                player.y = 9 * 16.0f - PLAYER_H;
                player.vx = player.vy = 0;
                player.grounded = true;
                player.invuln = 0.0f;
                for (int i = 0; i < 600 && state == ST_PLAY; ++i)
                    update(1.0f / 120.0f, Input{});
                stationSuitcaseKill =
                    (state == ST_DYING && deathCause == DEATH_SUITCASE);

                // Провал между рельсами: падение в тоннель отнимает жизнь.
                resetWorld(5);
                state = ST_PLAY;
                monsters.clear();
                lives = START_LIVES;
                int pitTx = -1;
                for (int tx = 1; tx < lvl.w - 1; ++tx)
                    if (lvl.at(tx, 19) == '.') {
                        pitTx = tx;
                        break;
                    }
                if (pitTx >= 0) {
                    player = Body{};
                    player.w = 10;
                    player.h = PLAYER_H;
                    player.facing = 1;
                    player.x = pitTx * 16.0f + 3.0f;
                    player.y = 18 * 16.0f;
                    player.vx = player.vy = 0;
                    player.grounded = false;
                    player.invuln = 0;
                    for (int i = 0; i < 120; ++i)
                        update(1.0f / 120.0f, Input{});
                    stationFallKill =
                        (state == ST_DYING && deathCause == DEATH_FALL);
                }

                // Дверь в конце платформы ведёт на слайды, а затем в особняк.
                resetWorld(5);
                state = ST_PLAY;
                monsters.clear();
                for (CupItem& c : cups) {
                    c.taken = true;
                    lvl.rows[c.ty][c.tx] = '.';
                }
                cupsGot = static_cast<int>(cups.size());
                player.x = door.x + 8.0f;
                player.y = door.y + door.h - PLAYER_H;
                player.vx = player.vy = 0;
                player.grounded = true;
                player.invuln = 5.0f;
                for (int i = 0; i < 240; ++i)
                    update(1.0f / 120.0f, Input{});
                stationToMansion =
                    (state == ST_SLIDE && levelIndex == 5 &&
                     static_cast<int>(slideTexts.size()) == 2 &&
                     slideTexts[0] ==
                         "ОТСЮДА ОДНА ДОРОГА, ДО ЗАБРОШЕННОГО ОСОБНЯКА" &&
                     slideTexts[1] == "БОЛЬШЕ БЕЖАТЬ НЕКУДА");

                if (stationToMansion) {
                    Input confirm;
                    confirm.confirm = true;
                    update(1.0f / 120.0f, confirm);
                    update(1.0f / 120.0f, confirm);
                    mansionLoaded = (state == ST_PLAY && levelIndex == 6);
                }

                if (mansionLoaded) {
                    mansionW = lvl.w;
                    mansionH = lvl.h;
                    mansionSize = (lvl.w == 80 && lvl.h == 60);
                    mansionFloors = true;
                    for (int fi = 0; fi < MANSION_FLOOR_COUNT; ++fi)
                        if (lvl.at(50, MANSION_FLOOR_ROWS[fi]) != '=')
                            mansionFloors = false;
                    for (int ty = 0; ty < lvl.h; ++ty)
                        for (int tx = 0; tx < lvl.w; ++tx)
                            if (lvl.at(tx, ty) == 'S') ++mansionStairTiles;
                    mansionStairs = (mansionStairTiles == 60);

                    auto hasCup = [&](int tx, int ty) {
                        for (const CupItem& c : cups)
                            if (c.tx == tx && c.ty == ty) return true;
                        return false;
                    };
                    mansionCups = (static_cast<int>(cups.size()) == 3 &&
                                   hasCup(50, 57) && hasCup(50, 37) &&
                                   hasCup(55, 17));
                    mansionDoor = (std::fabs(door.x - 70 * TILE) < 0.1f &&
                                   std::fabs(door.y - 5 * TILE) < 0.1f &&
                                   std::fabs(door.w - 2 * TILE) < 0.1f &&
                                   std::fabs(door.h - 3 * TILE) < 0.1f);
                    mansionSpawnX = player.x;
                    mansionSpawnY = player.y;
                    mansionSpawn =
                        (std::fabs(player.x - (4 * TILE + 3.0f)) < 0.1f &&
                         std::fabs(player.y - (57 * TILE + TILE - PLAYER_H)) <
                             0.1f);

                    mansionMonsterCount = static_cast<int>(monsters.size());
                    int mz = 0, mv = 0, mn = 0, md = 0, mg = 0;
                    for (const Monster& m : monsters) {
                        if (m.type == 0) ++mz;
                        if (m.type == 1) ++mv;
                        if (m.type == 2) ++mn;
                        if (m.type == 3) ++md;
                        if (m.type == 5) ++mg;
                    }
                    mansionMonstersOk =
                        (mansionMonsterCount == 20 && mz == 5 && mv == 7 &&
                         mn == 4 && md == 3 && mg == 1);

                    // Паук дежурит на каждом из пяти игровых этажей.
                    mansionSpidersEveryFloor = true;
                    for (int fi = 1; fi < MANSION_FLOOR_COUNT; ++fi) {
                        int roomTop = MANSION_FLOOR_ROWS[fi - 1] + 1;
                        int roomBottom = MANSION_FLOOR_ROWS[fi] - 1;
                        bool found = false;
                        for (const Monster& m : monsters) {
                            if (m.type != 0) continue;
                            int my = static_cast<int>(
                                (m.b.y + m.b.h * 0.5f) / TILE);
                            if (my >= roomTop && my <= roomBottom) {
                                found = true;
                                break;
                            }
                        }
                        if (!found) mansionSpidersEveryFloor = false;
                    }

                    // Чемоданы особняка падают только на 2-м и 5-м этажах.
                    suitcases.clear();
                    suitcaseSpot = 0;
                    int secondFloorCases = 0, fifthFloorCases = 0;
                    bool suitcaseFloorsOk = true;
                    for (int i = 0; i < 6; ++i) {
                        spawnMansionSuitcase();
                        int row = static_cast<int>(
                            (suitcases.back().y + 0.5f) / TILE);
                        if (row == 48 - 9) ++secondFloorCases;
                        else if (row == 18 - 9) ++fifthFloorCases;
                        else suitcaseFloorsOk = false;
                    }
                    mansionSuitcase = (suitcaseFloorsOk &&
                                       secondFloorCases == 3 &&
                                       fifthFloorCases == 3);

                    mansionScaling = mansionMonstersOk;
                    for (const Monster& m : monsters) {
                        int baseHp = (m.type == 0) ? 3
                                   : (m.type == 1) ? 4
                                   : (m.type == 2) ? 3
                                   : (m.type == 3) ? 2 : 3;
                        float baseW = (m.type == 0) ? 16.0f
                                    : (m.type == 3) ? 24.0f : 14.0f;
                        float baseH = (m.type == 0) ? 18.0f
                                    : (m.type == 3) ? 14.0f : 26.0f;
                        int wantHp = std::max(
                            1, static_cast<int>(std::lround(baseHp * 1.75f)));
                        if (m.hp != wantHp || m.maxHp != wantHp ||
                            std::fabs(m.b.w - baseW * 1.15f) > 0.01f ||
                            std::fabs(m.b.h - baseH * 1.15f) > 0.01f)
                            mansionScaling = false;
                    }

                    // Дверь особняка ведёт на крышу: два слайда, затем
                    // загрузка восьмого уровня.
                    resetWorld(6);
                    state = ST_PLAY;
                    monsters.clear();
                    for (CupItem& c : cups) {
                        c.taken = true;
                        lvl.rows[c.ty][c.tx] = '.';
                    }
                    cupsGot = static_cast<int>(cups.size());
                    player.x = door.x + 8.0f;
                    player.y = door.y + door.h - PLAYER_H;
                    player.vx = player.vy = 0;
                    player.grounded = true;
                    player.invuln = 5.0f;
                    for (int i = 0; i < 240; ++i)
                        update(1.0f / 120.0f, Input{});
                    mansionToRoof =
                        (state == ST_SLIDE && levelIndex == 6 &&
                         static_cast<int>(slideTexts.size()) == 2 &&
                         slideTexts[0] == "НАКОНЕЦ-ТО! ПОПАЛСЯ!!!" &&
                         slideTexts[1] == "ЭТО ЕЩЁ ЧТО ТАКОЕ???");

                    if (mansionToRoof) {
                        Input confirm;
                        confirm.confirm = true;
                        update(1.0f / 120.0f, confirm);
                        update(1.0f / 120.0f, confirm);
                        roofLoaded = (state == ST_PLAY && levelIndex == 7);
                    }

                    if (roofLoaded) {
                        roofW = lvl.w;
                        roofH = lvl.h;
                        roofSize = (lvl.w == 80 && lvl.h == 19);

                        // На крыше только финальный гигант: 140 HP и
                        // прежние габариты, без общего масштабирования.
                        roofBossCount = 0;
                        roofBoss = true;
                        for (const Monster& m : monsters) {
                            if (m.type != 4) {
                                roofBoss = false;
                                continue;
                            }
                            ++roofBossCount;
                            if (m.hp != BOSS8_HP || m.maxHp != BOSS8_HP ||
                                std::fabs(m.b.w - BOSS_W) > 0.01f ||
                                std::fabs(m.b.h - BOSS_H) > 0.01f)
                                roofBoss = false;
                        }
                        roofBossStats =
                            (roofBossCount == 1 && roofBoss &&
                             BOSS8_HP == BOSS_HP * 2 &&
                             std::fabs(BOSS8_SPEED - BOSS_SPEED * 1.5f) <
                                 0.01f &&
                             std::fabs(BOSS8_THROW_CD - BOSS_THROW_CD / 1.06f) <
                                 0.001f);

                        roofPlatformTiles = 0;
                        for (int ty = 0; ty < lvl.h; ++ty)
                            for (int tx = 0; tx < lvl.w; ++tx)
                                if (lvl.at(tx, ty) == 'S')
                                    ++roofPlatformTiles;
                        roofPlatforms = (roofPlatformTiles == 52);

                        // Гигант швыряет гранаты крестом: влево, вправо,
                        // вверх и вниз.
                        grenades.clear();
                        for (const Monster& m : monsters) {
                            if (m.type != 4) continue;
                            throwBossGrenade4(m.b);
                            break;
                        }
                        bool gLeft = false, gRight = false;
                        bool gUp = false, gDown = false;
                        for (const Grenade& g : grenades) {
                            if (g.vx < -10.0f && g.vy < 0.0f) gLeft = true;
                            if (g.vx > 10.0f && g.vy < 0.0f) gRight = true;
                            if (std::fabs(g.vx) < 1.0f && g.vy < -100.0f)
                                gUp = true;
                            if (std::fabs(g.vx) < 1.0f && g.vy > 0.0f)
                                gDown = true;
                        }
                        roofGrenade4 = (grenades.size() == 4 && gLeft &&
                                        gRight && gUp && gDown);
                        grenades.clear();

                        // Дверь на крыше заперта, пока гигант жив.
                        resetWorld(7);
                        state = ST_PLAY;
                        monsters.clear();
                        player.x = door.x + 8.0f;
                        player.y = door.y + door.h - PLAYER_H;
                        player.vx = player.vy = 0;
                        player.grounded = true;
                        player.invuln = 5.0f;
                        for (int i = 0; i < 120; ++i)
                            update(1.0f / 120.0f, Input{});
                        roofDoorLocked =
                            (state == ST_PLAY && levelIndex == 7 &&
                             !bossDefeated);

                        // Первый этап: экзоскелет ломается на половине
                        // здоровья, гибнет, но дверь не открывает — из него
                        // выпадают пять бриллиантов.
                        resetWorld(7);
                        state = ST_PLAY;
                        int roofBossIdx = -1;
                        for (size_t i = 0; i < monsters.size(); ++i)
                            if (monsters[i].type == 4) {
                                roofBossIdx = static_cast<int>(i);
                                break;
                            }
                        if (roofBossIdx >= 0) {
                            // Ровно на половине здоровья экзоскелет ломается:
                            // хитбокс сжимается до роста Коляна.
                            for (int i = 0; i < BOSS8_HP / 2; ++i)
                                damageMonster(monsters[roofBossIdx], 1, 1.0f);
                            const Monster& rb = monsters[roofBossIdx];
                            roofBossBreaks =
                                (rb.hp * 2 <= rb.maxHp &&
                                 std::fabs(rb.b.w - 10.0f) < 0.01f &&
                                 std::fabs(rb.b.h - PLAYER_H) < 0.01f);
                            for (int i = 0; i < BOSS8_HP / 2; ++i)
                                damageMonster(monsters[roofBossIdx], 1, 1.0f);
                            bool roofExoDown =
                                (monsters[roofBossIdx].dead &&
                                 roofExoDead && !bossDefeated);
                            // Из экзоскелета должны выпасть пять бриллиантов,
                            // без золотых слитков.
                            int diamondCount = 0, diamondSum = 0, roofGold = 0;
                            for (const Jewel& jw : jewelry) {
                                if (jw.type == 4) ++roofGold;
                                if (jw.type != 3) continue;
                                ++diamondCount;
                                diamondSum += JEWEL_SCORE[jw.type];
                            }
                            int beforeDiamonds = score;
                            for (const Jewel& jw : jewelry) {
                                if (jw.type != 3 || jw.taken) continue;
                                player.x = jw.x - 1.0f;
                                player.y = jw.y - 1.0f;
                                player.vx = player.vy = 0;
                                player.grounded = true;
                                checkPickups();
                            }
                            roofDiamonds =
                                (diamondCount == DIAMOND_DROPS &&
                                 diamondSum ==
                                     DIAMOND_DROPS * DIAMOND_SCORE &&
                                 score - beforeDiamonds ==
                                     DIAMOND_DROPS * DIAMOND_SCORE &&
                                 roofGold == 0 && roofExoDown);

                            // Собраны все бриллианты — сцена с маской и
                            // слайд «ЧЕРТ, ЭТО ПРАВАЯ РУКА ЛЁХИ».
                            for (int i = 0; i < 8 && state == ST_PLAY; ++i)
                                update(1.0f / 120.0f, Input{});
                            roofMask = (state == ST_MASK &&
                                        roofStage == 1 && !bossDefeated);

                            Input okay;
                            okay.confirm = true;
                            update(1.0f / 120.0f, okay);
                            roofSlide =
                                (state == ST_SLIDE && slideInLevel &&
                                 slideTexts.size() == 1 &&
                                 slideTexts[0] ==
                                     "ЧЕРТ, ЭТО ПРАВАЯ РУКА ЛЁХИ");
                            update(1.0f / 120.0f, okay);

                            // Этап 2: четыре братка с пистолетами.
                            roofWave2 = (state == ST_PLAY &&
                                         roofStage == 2 &&
                                         monsters.size() == 4);
                            for (const Monster& wm : monsters)
                                if (wm.type != 2 || wm.lexa) roofWave2 = false;
                            for (size_t i = 0; i < monsters.size(); ++i)
                                damageMonster(monsters[i], 99, 1.0f);
                            for (int i = 0; i < 4; ++i)
                                update(1.0f / 120.0f, Input{});

                            // Этап 3: три метателя гранат.
                            roofWave3 = (state == ST_PLAY &&
                                         roofStage == 3 &&
                                         monsters.size() == 3);
                            for (const Monster& wm : monsters)
                                if (wm.type != 5) roofWave3 = false;
                            for (size_t i = 0; i < monsters.size(); ++i)
                                damageMonster(monsters[i], 99, 1.0f);
                            for (int i = 0; i < 4; ++i)
                                update(1.0f / 120.0f, Input{});

                            // Этап 4: сам Лёха — ростом с Коляна, 140 HP,
                            // те же повадки, что у экзоскелета.
                            roofLexa = (state == ST_PLAY &&
                                        roofStage == 4 &&
                                        monsters.size() == 1);
                            if (!monsters.empty()) {
                                const Monster& lm = monsters[0];
                                roofLexa = roofLexa && lm.type == 4 &&
                                           lm.lexa &&
                                           lm.hp == BOSS8_HP &&
                                           lm.maxHp == BOSS8_HP &&
                                           std::fabs(lm.b.w - 10.0f) < 0.01f &&
                                           std::fabs(lm.b.h - PLAYER_H) < 0.01f;
                                // Лёха не должен меняться в размере на
                                // половине здоровья, в отличие от экзоскелета.
                                const float lexaW = lm.b.w, lexaH = lm.b.h;
                                for (int i = 0; i < BOSS8_HP / 2; ++i)
                                    damageMonster(monsters[0], 1, 1.0f);
                                roofLexaNoResize =
                                    (monsters[0].hp * 2 <= monsters[0].maxHp &&
                                     std::fabs(monsters[0].b.w - lexaW) < 0.01f &&
                                     std::fabs(monsters[0].b.h - lexaH) < 0.01f);
                                for (int i = 0; i < BOSS8_HP / 2; ++i)
                                    damageMonster(monsters[0], 1, 1.0f);
                                // Из Лёхи выпадают пять бриллиантов, семь
                                // разных украшений и чемодан последним.
                                int lexaDiamonds = 0, lexaJewels = 0, lexaCases = 0;
                                for (const Jewel& jw : jewelry) {
                                    if (jw.taken) continue;
                                    if (jw.type == 3) ++lexaDiamonds;
                                    else if (jw.type <= 2) ++lexaJewels;
                                    else if (jw.type == 5) ++lexaCases;
                                }
                                bool caseLast = (!jewelry.empty() &&
                                                 jewelry.back().type == 5);
                                roofLexaDown =
                                    (monsters[0].dead && bossDefeated &&
                                     lexaDiamonds == DIAMOND_DROPS &&
                                     lexaJewels == LEXA_JEWELS &&
                                     lexaCases == 1 && caseLast);

                                // Пока остальные награды не собраны, чемодан
                                // поднимать нельзя.
                                const int caseIdx =
                                    static_cast<int>(jewelry.size()) - 1;
                                if (caseIdx >= 0) {
                                    const Jewel& cw = jewelry[caseIdx];
                                    player.x = cw.x - 1.0f;
                                    player.y = cw.y - 1.0f;
                                    player.vx = player.vy = 0;
                                    player.grounded = true;
                                    checkPickups();
                                    roofCaseLocked =
                                        (state == ST_PLAY &&
                                         !jewelry[caseIdx].taken);
                                }

                                // Собираем всё, кроме чемодана.
                                for (Jewel& jw : jewelry)
                                    if (jw.type != 5) jw.taken = true;

                                // Теперь чемодан поднимается и запускает
                                // полноэкранную анимацию без очков.
                                int scoreBeforeCase = score;
                                const Jewel& cw = jewelry[caseIdx];
                                player.x = cw.x - 1.0f;
                                player.y = cw.y - 1.0f;
                                player.vx = player.vy = 0;
                                player.grounded = true;
                                checkPickups();
                                roofCaseCutscene =
                                    (state == ST_CASE &&
                                     jewelry[caseIdx].taken &&
                                     score == scoreBeforeCase);
                                Input okay2;
                                okay2.confirm = true;
                                update(1.0f / 120.0f, okay2);
                                roofCaseSlide =
                                    (state == ST_SLIDE && slideInLevel &&
                                     slideResumeStage == 0 &&
                                     slideTexts.size() == 1 &&
                                     slideTexts[0] ==
                                         "ПРИВЕТ ТЕБЕ ОТ БРАТВЫ, БРАТОК");
                                update(1.0f / 120.0f, okay2);
                                roofCaseCutscene =
                                    roofCaseCutscene && state == ST_PLAY &&
                                    roofStage == 4;
                            }
                        }

                        player.x = door.x + 8.0f;
                        player.y = door.y + door.h - PLAYER_H;
                        player.vx = player.vy = 0;
                        player.grounded = true;
                        player.invuln = 5.0f;
                        for (int i = 0; i < 240; ++i)
                            update(1.0f / 120.0f, Input{});
                        roofFinalWin = (roofLexaDown && state == ST_WIN);
                    }
                }
            }
        }
    }
    SDL_Log("bossfight: math=%d pellets=%d gold=%d jeepslide=%d state=%d kills=%d",
            bossMath ? 1 : 0, bossPellets ? 1 : 0, bossGold ? 1 : 0,
            jeepSlide ? 1 : 0, state, kills);
    SDL_Log("sawmill: loaded=%d size=%dx%d cups=%d door=%.0fx%.0f at %.0f,%.0f "
            "spawn=%.0f,%.0f monsters=%d spiders=%d grenadiers=%d floors=%d "
            "ladders=%d stairs=%d ok=%d",
            sawmillLoaded ? 1 : 0, sawmillW, sawmillH,
            static_cast<int>(cups.size()), door.w, door.h, door.x, door.y,
            sawmillSpawnX, sawmillSpawnY, sawmillMonsters, sawmillSpiders,
            sawmillGrenadiers, sawmillTwoFloors ? 1 : 0, sawmillLadders,
            sawmillStairTiles,
            (sawmillLoaded && sawmillSize && sawmillCups && sawmillDoor &&
             sawmillSpawn && sawmillMonsters == 10 && sawmillSpiders == 0 &&
             sawmillGrenadiers == 3 && sawmillTwoFloors &&
             sawmillLadders == 0 && sawmillStairTiles == 20)
                ? 1
                : 0);
    SDL_Log("grenadier: still=%d throws=%d ok=%d",
            grenadierStill ? 1 : 0, grenadierThrows ? 1 : 0,
            (grenadierStill && grenadierThrows) ? 1 : 0);
    SDL_Log("sawmilldoor: slide=%d state=%d level=%d ok=%d",
            sawmillToStation ? 1 : 0, sawmillSlideState, levelIndex,
            sawmillToStation ? 1 : 0);
    SDL_Log("station: loaded=%d size=%dx%d floors=%d pits=%d stairs=%d "
            "stumps=%d monsters=%d scaling=%d clean=%d notraps=%d "
            "suitcase=%d suitcasefixed=%d suitcasekill=%d fallkill=%d "
            "tomansion=%d ok=%d",
            stationLoaded ? 1 : 0, stationW, stationH,
            stationTwoFloors ? 1 : 0, stationPitTiles, stationStairTiles,
            stationStumpTiles, stationMonsterCount, stationScaling ? 1 : 0,
            stationUnderPitClear ? 1 : 0, stationNoLaddersOrTraps ? 1 : 0,
            stationSuitcaseSpawn ? 1 : 0, stationSuitcaseFixed ? 1 : 0,
            stationSuitcaseKill ? 1 : 0,
            stationFallKill ? 1 : 0, stationToMansion ? 1 : 0,
            (stationLoaded && stationSize && stationTwoFloors &&
             stationPits && stationStairs && stationStumps &&
             stationMonstersOk && stationScaling && stationUnderPitClear &&
             stationNoLaddersOrTraps && stationSuitcaseSpawn &&
             stationSuitcaseFixed && stationSuitcaseKill &&
             stationFallKill && stationToMansion)
                ? 1
                : 0);
    SDL_Log("mansion: loaded=%d size=%dx%d floors=%d stairs=%d cups=%d "
            "door=%d spawn=%d<%.0f,%.0f> monsters=%d spiders=%d case=%d "
            "scaling=%d toroof=%d ok=%d",
            mansionLoaded ? 1 : 0, mansionW, mansionH,
            mansionFloors ? 1 : 0, mansionStairTiles, mansionCups ? 1 : 0,
            mansionDoor ? 1 : 0, mansionSpawn ? 1 : 0,
            mansionSpawnX, mansionSpawnY, mansionMonsterCount,
            mansionSpidersEveryFloor ? 1 : 0, mansionSuitcase ? 1 : 0,
            mansionScaling ? 1 : 0, mansionToRoof ? 1 : 0,
            (mansionLoaded && mansionSize && mansionFloors &&
             mansionStairs && mansionCups && mansionDoor && mansionSpawn &&
             mansionMonstersOk && mansionSpidersEveryFloor &&
             mansionSuitcase && mansionScaling && mansionToRoof)
                ? 1
                : 0);
    SDL_Log("roof: loaded=%d size=%dx%d boss=%d platforms=%d locked=%d "
            "grenades4=%d breaks=%d diamonds=%d mask=%d slide=%d wave2=%d "
            "wave3=%d lexa=%d lexaresize=%d lexadown=%d caselock=%d case=%d "
            "caseslide=%d finalwin=%d ok=%d",
            roofLoaded ? 1 : 0, roofW, roofH, roofBossCount,
            roofPlatformTiles, roofDoorLocked ? 1 : 0,
            roofGrenade4 ? 1 : 0, roofBossBreaks ? 1 : 0,
            roofDiamonds ? 1 : 0, roofMask ? 1 : 0, roofSlide ? 1 : 0,
            roofWave2 ? 1 : 0, roofWave3 ? 1 : 0, roofLexa ? 1 : 0,
            roofLexaNoResize ? 1 : 0, roofLexaDown ? 1 : 0,
            roofCaseLocked ? 1 : 0, roofCaseCutscene ? 1 : 0,
            roofCaseSlide ? 1 : 0, roofFinalWin ? 1 : 0,
            (roofLoaded && roofSize && roofBossStats && roofPlatforms &&
             roofDoorLocked && roofGrenade4 && roofBossBreaks &&
             roofDiamonds && roofMask && roofSlide && roofWave2 &&
             roofWave3 && roofLexa && roofLexaNoResize && roofLexaDown &&
             roofCaseLocked && roofCaseCutscene && roofCaseSlide &&
             roofFinalWin)
                ? 1
                : 0);

    // 9. Лестницы второго уровня — тот же зигзаг из двух тайлов, что и в первом.
    bool level2Stairs = false;
    if (level2) {
        resetWorld(1);
        state = ST_PLAY;
        monsters.clear();
        player = Body{};
        player.w = 10;
        player.h = PLAYER_H;
        player.x = 40 * 16.0f + 3.0f;          // в полосе перекрытия ступеней
        player.y = 32 * 16.0f - PLAYER_H;      // нижний этаж
        player.facing = 1;
        snapCamera();
        bool reached = false;
        for (int i = 0; i < 6000; ++i) {
            Input in;
            in.jumpHeld = true;
            if (player.grounded && player.jumpBuf <= 0.0f) in.spacePressed = true;
            update(1.0f / 120.0f, in);
            if (player.grounded && player.y + player.h <= 113.0f) {
                reached = true;
                break;
            }
        }
        if (reached) {
            // Отпускаем прыжок: Колян должен остаться стоять на верхней ступени.
            for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
            level2Stairs = (player.grounded && player.y + player.h <= 114.0f);
        }
        SDL_Log("stairs2: x=%.1f feet=%.1f climbed=%d", player.x,
                player.y + player.h, level2Stairs ? 1 : 0);
    }

    // 10. Главное меню, настройки и переназначение клавиш.
    resetWorld(0);
    state = ST_TITLE;
    menuIndex = 0;
    controls.reset();
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool menuStart = (state == ST_PLAY);

    // Пункт «СЕТЕВАЯ ИГРА» открывает сетевое меню, а на настольной
    // сборке создание лобби запрещено и объясняет причину.
    state = ST_TITLE;
    menuIndex = 2;
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool menuMultiplayer = (state == ST_MULTIPLAYER);
    netStatus.clear();
    mpBeginHost();
    bool netDesktopBlocked = (!netSupported() && netMode == NET_OFF &&
                              state == ST_MULTIPLAYER && !netStatus.empty());
    mpEndTextEdit();
    state = ST_TITLE;
    menuIndex = 1;
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool menuSettings = (state == ST_SETTINGS && settingsIndex == 0);

    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool bindWaiting = (bindTarget == CA_LEFT && bindSlot == 0);
    assignBind(SDL_SCANCODE_Q);
    bool menuRebind = (controls.keys[CA_LEFT][0] == SDL_SCANCODE_Q &&
                       bindTarget < 0);

    // Вторая клавиша того же действия.
    settingsSlot = 1;
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool bindWaiting2 = (bindTarget == CA_LEFT && bindSlot == 1);
    assignBind(SDL_SCANCODE_E);
    bool menuRebind2 = (controls.keys[CA_LEFT][1] == SDL_SCANCODE_E);

    {
        Input in;
        in.back = true;
        update(1.0f / 120.0f, in);
    }
    bool settingsBack = (state == ST_TITLE && menuIndex == 1);

    state = ST_PLAY;
    const float beforeExitX = player.x;
    const float beforeExitY = player.y;
    const float beforeExitTime = timeSec;
    {
        Input in;
        in.back = true;
        update(1.0f / 120.0f, in);
    }
    bool exitPrompt = (state == ST_PLAY && exitAction == EXIT_LEVEL && !exitAccepted);
    {
        Input in;
        in.right = in.shootPressed = in.restart = true;
        update(1.0f, in);
    }
    bool exitPaused = (state == ST_PLAY && player.x == beforeExitX &&
                       player.y == beforeExitY && timeSec == beforeExitTime + 1.0f / 120.0f);
    {
        Input in;
        in.confirm = true; // выбранное по умолчанию «Нет»
        update(1.0f / 120.0f, in);
    }
    bool exitCancelled = (state == ST_PLAY && exitAction == EXIT_NONE);
    requestExit(EXIT_LEVEL);
    {
        Input in;
        in.back = true;
        update(1.0f / 120.0f, in);
    }
    bool exitBack = (state == ST_PLAY && exitAction == EXIT_NONE);
    requestExit(EXIT_LEVEL);
    {
        Input in;
        in.menuDown = true;
        update(1.0f / 120.0f, in);
        in = Input{};
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool escMenu = (state == ST_TITLE && exitAction == EXIT_NONE);

    // Esc в главном меню открывает тот же диалог, что и «Выход».
    {
        Input in;
        in.back = true;
        update(1.0f / 120.0f, in);
    }
    bool escQuitPrompt = (state == ST_TITLE && !quitRequested &&
                          exitAction == EXIT_GAME && !exitAccepted);
    {
        Input in;
        in.back = true;
        update(1.0f / 120.0f, in);
    }
    bool escQuitCancel = (state == ST_TITLE && !quitRequested && exitAction == EXIT_NONE);

    // После отмены выхода повторный запрос закрывает игру сразу, без диалога.
    requestExit(EXIT_GAME);
    bool exitSkip = (quitRequested && exitAction == EXIT_NONE);
    quitRequested = false;
    exitSkipPrompt = false;

    // «Выход» открывает подтверждение, отмена оставляет игру открытой.
    menuIndex = 3;
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool quitPrompt = (!quitRequested && exitAction == EXIT_GAME && !exitAccepted);
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool quitCancelled = (!quitRequested && exitAction == EXIT_NONE && state == ST_TITLE);
    // Тот же запрос используется для SDL_QUIT (крестик окна, Alt+F4).
    exitSkipPrompt = false; // отмена выше уже взвела быстрый выход
    requestExit(EXIT_GAME);
    {
        Input in;
        in.back = true;
        update(1.0f / 120.0f, in);
    }
    bool quitBack = (!quitRequested && exitAction == EXIT_NONE);
    exitSkipPrompt = false; // проверяем обычный диалог с выбором «ДА»
    requestExit(EXIT_GAME);
    {
        Input in;
        in.menuDown = true;
        update(1.0f / 120.0f, in);
        requestExit(EXIT_GAME); // повторный запрос не сбрасывает выбор
        in = Input{};
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool exitQuits = quitRequested && exitAction == EXIT_NONE;
    quitRequested = false;
    menuIndex = 0;
    controls.reset();

    // Прицел следует за направлением движения: вверх/вниз теми же клавишами.
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = 5 * 16.0f + 3.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    {
        Input in;
        in.up = true;
        update(1.0f / 120.0f, in);
    }
    bool moveAimUp = (player.lookY == -1);
    {
        Input in;
        in.down = true;
        update(1.0f / 120.0f, in);
    }
    bool moveAimDown = (player.lookY == 1);
    update(1.0f / 120.0f, Input{});
    bool moveAimFwd = (player.lookY == 0);
    bool moveAimOk = moveAimUp && moveAimDown && moveAimFwd;

    bool menuOk = menuStart && menuMultiplayer && netDesktopBlocked &&
                  menuSettings && bindWaiting && menuRebind &&
                  bindWaiting2 && menuRebind2 && settingsBack && escMenu &&
                  escQuitPrompt && escQuitCancel && exitSkip && exitQuits &&
                  moveAimOk && exitPrompt && exitPaused &&
                  exitCancelled && exitBack && quitPrompt && quitCancelled && quitBack;
    SDL_Log("exitconfirm: level=%d pause=%d cancel=%d back=%d quit=%d cancel=%d back=%d skip=%d",
            exitPrompt, exitPaused, exitCancelled, exitBack,
            quitPrompt, quitCancelled, quitBack, exitSkip);
    SDL_Log("menu: start=%d mp=%d netblocked=%d settings=%d bind=%d/%d "
            "rebind=%d/%d back=%d esc=%d escquit=%d esccancel=%d exit=%d "
            "moveaim=%d/%d/%d ok=%d",
            menuStart ? 1 : 0, menuMultiplayer ? 1 : 0,
            netDesktopBlocked ? 1 : 0, menuSettings ? 1 : 0,
            bindWaiting ? 1 : 0, bindWaiting2 ? 1 : 0,
            menuRebind ? 1 : 0, menuRebind2 ? 1 : 0,
            settingsBack ? 1 : 0, escMenu ? 1 : 0, escQuitPrompt ? 1 : 0,
            escQuitCancel ? 1 : 0,
            exitQuits ? 1 : 0, moveAimUp ? 1 : 0,
            moveAimDown ? 1 : 0, moveAimFwd ? 1 : 0, menuOk ? 1 : 0);

    // DEV-чит: Ctrl+R создаёт дверь, вход в неё открывает выбор уровня,
    // подтверждение загружает выбранный уровень.
    resetWorld(0);
    state = ST_PLAY;
    secretDoorActive = false;
    toggleSecretDoor();
    bool devDoorSpawned = secretDoorActive && secretDoor.w > 0.0f;

    player.x = secretDoor.x + 2.0f;
    player.y = secretDoor.y + secretDoor.h - player.h;
    player.vx = player.vy = 0;
    player.grounded = true;
    update(1.0f / 120.0f, Input{});
    bool devDoorOpens = (state == ST_LEVEL_SELECT);

    levelSelectIndex = 1;
    {
        Input in;
        in.confirm = true;
        update(1.0f / 120.0f, in);
    }
    bool devSelectLoads = (state == ST_PLAY && levelIndex == 1);
    bool devSecretOk = devDoorSpawned && devDoorOpens && devSelectLoads;
    SDL_Log("devsecret: door=%d open=%d load=%d ok=%d",
            devDoorSpawned ? 1 : 0, devDoorOpens ? 1 : 0,
            devSelectLoads ? 1 : 0, devSecretOk ? 1 : 0);

    // Сетевой протокол без реального Android: проверяем разбор лобби,
    // общий кубок и то, что дверь открывает только хост.
    resetWorld(0);
    netMode = NET_HOST;
    netLocalId = 1;
    netHostId = 1;
    netGame = false;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    {
        NetPlayer host;
        host.id = 1;
        host.name = "ХОСТ";
        host.avatar = 0;
        host.host = true;
        host.local = true;
        netPlayers.push_back(host);
    }
    NetEvent hello;
    hello.type = NET_EV_PAYLOAD;
    hello.endpoint = "ep-client";
    hello.data = "HELLO|ЛЁХА|3";
    handleNetEvent(hello);
    bool netHelloOk = (netPlayers.size() == 2 &&
                       netPlayers[1].name == "ЛЁХА" &&
                       netPlayers[1].avatar == 3 &&
                       !netPlayers[1].host);

    netMode = NET_CLIENT;
    netLocalId = 2;
    netHostId = 1;
    netPlayers.clear();
    netRemotes.clear();
    state = ST_MULTIPLAYER;
    NetEvent lobby;
    lobby.type = NET_EV_PAYLOAD;
    lobby.data = "LOBBY|1,ХОСТ,0,1;2,Я,3,0";
    handleNetEvent(lobby);
    bool netLobbyOk = (netPlayers.size() == 2 &&
                       netPlayers[0].local == false &&
                       netPlayers[1].local == true &&
                       netRemotes.size() == 1 &&
                       state == ST_LOBBY);

    resetWorld(0);
    netMode = NET_CLIENT;
    int totalCups = static_cast<int>(cups.size());
    cupsGot = totalCups - 1;
    NetEvent cup;
    cup.type = NET_EV_PAYLOAD;
    cup.data = "CUP|0|0";
    handleNetEvent(cup);
    bool netCupOk = (cupsGot == totalCups && cups[0].taken);

    resetWorld(0);
    netMode = NET_HOST;
    netLocalId = 1;
    netHostId = 1;
    cupsGot = static_cast<int>(cups.size());
    NetEvent door;
    door.type = NET_EV_PAYLOAD;
    door.data = "DOOR|0";
    handleNetEvent(door);
    bool netDoorOk = (state == ST_SLIDE && slideNextLevel == 1);

    // DEATHMATCH: режим приходит из лобби, старт собирает арену без монстров,
    // хост считает попадания по игрокам, а смерть даёт фраг и возрождение.
    netMode = NET_CLIENT;
    netLocalId = 2;
    netHostId = 1;
    netGame = false;
    netPlayers.clear();
    netRemotes.clear();
    {
        NetPlayer host;
        host.id = 1; host.name = "ХОСТ"; host.avatar = 0;
        host.host = true; host.local = false;
        netPlayers.push_back(host);
        NetPlayer guest;
        guest.id = 2; guest.name = "ЛЁХА"; guest.avatar = 3;
        guest.host = false; guest.local = true;
        netPlayers.push_back(guest);
    }
    state = ST_MULTIPLAYER;
    NetEvent dmLobby;
    dmLobby.type = NET_EV_PAYLOAD;
    dmLobby.data = "LOBBY|1,ХОСТ,0,1;2,ЛЁХА,3,0|1";
    handleNetEvent(dmLobby);
    bool dmLobbyOk = (mpMode == 1 && state == ST_LOBBY);

    resetWorld(0);
    netMode = NET_HOST;
    netLocalId = 1;
    netHostId = 1;
    netGame = false;
    netPlayers.clear();
    netRemotes.clear();
    {
        NetPlayer host;
        host.id = 1; host.name = "ХОСТ"; host.avatar = 0;
        host.host = true; host.local = true;
        netPlayers.push_back(host);
        NetPlayer guest;
        guest.id = 2; guest.name = "ЛЁХА"; guest.avatar = 3;
        guest.host = false; guest.local = false;
        netPlayers.push_back(guest);
    }
    mpStartCoop(24680, 7, 1);
    netGame = true;
    bool dmStartOk = (mpMode == 1 && state == ST_PLAY && levelIndex == 7 &&
                      monsters.empty() && cups.empty() && dmHp == DM_HP &&
                      dmArmor == DM_ARMOR_HITS && dmWeapon == 0 &&
                      dmAmmo[1] == DM_RIFLE_MAG &&
                      netPlayers.size() == 2 && netRemotes.size() == 1 &&
                      netPlayers[1].armor == DM_ARMOR_HITS);

    // Запоминаем проверенную точку стрельбы до шагов физики.
    const float dmSafeX = player.x;
    const float dmSafeY = player.y;

    if (!netRemotes.empty()) {
        netRemotes[0].body.x = player.x + 28.0f;
        netRemotes[0].body.y = player.y;
        netRemotes[0].targetX = netRemotes[0].body.x;
        netRemotes[0].targetY = netRemotes[0].body.y;
        netRemotes[0].hp = DM_HP;
        netRemotes[0].armor = DM_ARMOR_HITS;
    }
    float dmOx = player.x + player.w + 1.0f;
    float dmOy = player.y + 12.0f;
    // Дробовик: семь дробин, шесть гасит броня, седьмая снимает 10 HP.
    mpDmHostFire(1, dmOx, dmOy, 0.0f, 1);
    bool dmHitOk = (netPlayers[1].hp == DM_HP - DM_PELLET_DMG &&
                    netPlayers[1].armor == 0 && !netRemotes.empty() &&
                    netRemotes[0].hp == DM_HP - DM_PELLET_DMG &&
                    netRemotes[0].armor == 0);

    netPlayers[1].hp = 5;
    netPlayers[1].armor = 0;
    if (!netRemotes.empty()) {
        netRemotes[0].hp = 5;
        netRemotes[0].armor = 0;
    }
    int fragsBefore = netPlayers[0].frags;
    mpDmHostFire(1, dmOx, dmOy, 0.0f, 1);
    bool dmKillOk = (netPlayers[1].hp == 0 &&
                     netPlayers[0].frags == fragsBefore + 1 &&
                     netPlayers[1].respawnTimer > 0.0f);

    updateDeathmatch(DM_RESPAWN_TIME + 0.1f, Input{});
    bool dmRespawnOk = (netPlayers[1].hp == DM_HP &&
                        netPlayers[1].armor == DM_ARMOR_HITS &&
                        (netRemotes.empty() ||
                         (netRemotes[0].hp == DM_HP &&
                          netRemotes[0].armor == DM_ARMOR_HITS)));

    // S меняет оружие: автомат получает свой магазин.
    if (!netRemotes.empty()) {
        netRemotes[0].body.x = player.x + 28.0f;
        netRemotes[0].body.y = player.y;
        netRemotes[0].targetX = netRemotes[0].body.x;
        netRemotes[0].targetY = netRemotes[0].body.y;
    }
    Input dmSwitch;
    dmSwitch.weaponSwitch = true;
    updateDeathmatch(1.0f / 60.0f, dmSwitch);
    bool dmSwitchOk = (dmWeapon == 1 && mag == DM_RIFLE_MAG);

    // После шага физики цель и дуло пересчитываем: игрок мог сместиться.
    // Возвращаем игрока в проверенную точку, откуда дробовик уже попадал.
    auto aimAtTarget = [&]() {
        player.x = dmSafeX;
        player.y = dmSafeY;
        player.vx = player.vy = 0;
        if (!netRemotes.empty()) {
            netRemotes[0].body.x = player.x + 28.0f;
            netRemotes[0].body.y = player.y;
            netRemotes[0].body.vx = netRemotes[0].body.vy = 0;
            netRemotes[0].targetX = netRemotes[0].body.x;
            netRemotes[0].targetY = netRemotes[0].body.y;
        }
        dmOx = player.x + player.w + 1.0f;
        dmOy = player.y + 12.0f;
    };

    // Автомат: одна пуля, броня гасит её целиком.
    aimAtTarget();
    netPlayers[1].hp = DM_HP;
    netPlayers[1].armor = DM_ARMOR_HITS;
    if (!netRemotes.empty()) {
        netRemotes[0].hp = DM_HP;
        netRemotes[0].armor = DM_ARMOR_HITS;
    }
    mpDmHostFire(1, dmOx, dmOy, 0.0f, 1, 1);
    bool dmRifleArmorOk = (netPlayers[1].hp == DM_HP &&
                           netPlayers[1].armor == DM_ARMOR_HITS - 1);
    netPlayers[1].armor = 0;
    netPlayers[1].hp = DM_HP;
    if (!netRemotes.empty()) {
        netRemotes[0].armor = 0;
        netRemotes[0].hp = DM_HP;
    }
    mpDmHostFire(1, dmOx, dmOy, 0.0f, 1, 1);
    bool dmRifleOk = (netPlayers[1].hp == DM_HP - DM_RIFLE_DMG);

    netMode = NET_CLIENT;
    netLocalId = 2;
    netHostId = 1;
    netGame = true;
    mpMode = 1;
    dmHp = DM_HP;
    dmArmor = DM_ARMOR_HITS;
    dmFrags = 0;
    state = ST_PLAY;
    NetEvent dmHitEv;
    dmHitEv.type = NET_EV_PAYLOAD;
    dmHitEv.data = "DMHIT|2|1|40|0|100|120|4";
    handleNetEvent(dmHitEv);
    bool dmClientHitOk = (dmHp == 40 && dmArmor == 4);

    tracers.clear();
    NetEvent dmFireEv;
    dmFireEv.type = NET_EV_PAYLOAD;
    dmFireEv.data = "DMFIRE|1|7|100|120|0|1";
    handleNetEvent(dmFireEv);
    bool dmFireOk = (static_cast<int>(tracers.size()) == PELLET_COUNT);

    // Автомат рисует один трассер вместо веера дроби.
    tracers.clear();
    NetEvent dmRifleFireEv;
    dmRifleFireEv.type = NET_EV_PAYLOAD;
    dmRifleFireEv.data = "DMFIRE|1|7|100|120|0|1|1";
    handleNetEvent(dmRifleFireEv);
    bool dmRifleFireOk = (static_cast<int>(tracers.size()) == 1);

    NetEvent dmScoreEv;
    dmScoreEv.type = NET_EV_PAYLOAD;
    dmScoreEv.data = "DMSCORE|1,3,100,6;2,1,40,4";
    handleNetEvent(dmScoreEv);
    bool dmScoreOk = (dmFrags == 1 && dmHp == 40 && dmArmor == 4 &&
                      netPlayers.size() == 2 && netPlayers[0].frags == 3 &&
                      netPlayers[0].armor == 6);

    NetEvent dmRespawnEv;
    dmRespawnEv.type = NET_EV_PAYLOAD;
    dmRespawnEv.data = "DMRESPAWN|2|710|2480|100|6";
    handleNetEvent(dmRespawnEv);
    bool dmClientRespawnOk = (dmHp == DM_HP && dmArmor == DM_ARMOR_HITS &&
                              std::fabs(player.x - 71.0f) < 1.0f);

    NetEvent dmWinEv;
    dmWinEv.type = NET_EV_PAYLOAD;
    dmWinEv.data = "DMWIN|1";
    handleNetEvent(dmWinEv);
    bool dmWinOk = (state == ST_WIN && dmWinnerId == 1);
    mpMode = 0;
    dmWinnerId = 0;

    netMode = NET_OFF;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    netLocalId = netHostId = 0;
    bool netOk = netHelloOk && netLobbyOk && netCupOk && netDoorOk &&
                 dmLobbyOk && dmStartOk && dmHitOk && dmKillOk &&
                 dmRespawnOk && dmClientHitOk && dmFireOk && dmScoreOk &&
                 dmClientRespawnOk && dmWinOk && dmSwitchOk &&
                 dmRifleArmorOk && dmRifleOk && dmRifleFireOk;
    SDL_Log("netproto: hello=%d lobby=%d cup=%d door=%d ok=%d",
            netHelloOk ? 1 : 0, netLobbyOk ? 1 : 0,
            netCupOk ? 1 : 0, netDoorOk ? 1 : 0, netOk ? 1 : 0);
    SDL_Log("deathmatch: lobby=%d start=%d hit=%d kill=%d respawn=%d "
            "chit=%d fire=%d score=%d crespawn=%d win=%d switch=%d "
            "rar=%d rifle=%d rfire=%d ok=%d",
            dmLobbyOk ? 1 : 0, dmStartOk ? 1 : 0, dmHitOk ? 1 : 0,
            dmKillOk ? 1 : 0, dmRespawnOk ? 1 : 0, dmClientHitOk ? 1 : 0,
            dmFireOk ? 1 : 0, dmScoreOk ? 1 : 0, dmClientRespawnOk ? 1 : 0,
            dmWinOk ? 1 : 0, dmSwitchOk ? 1 : 0, dmRifleArmorOk ? 1 : 0,
            dmRifleOk ? 1 : 0, dmRifleFireOk ? 1 : 0, netOk ? 1 : 0);

    // Снимок мира: хост упаковывает монстров, пули, гранаты, кубки и
    // украшения — клиент обязан применить всё это из одного пакета.
    resetWorld(0);
    netMode = NET_HOST;
    netGame = true;
    if (!monsters.empty()) {
        monsters[0].hp = 13;
        monsters[0].maxHp = 13;
    }
    float worldMonX = monsters.empty() ? 0.0f : monsters[0].b.x;
    score = 4321;
    kills = 2;
    if (!cups.empty()) takeCup(0, false);
    int worldCups = cupsGot;
    int worldScore = score;
    int worldMonsters = static_cast<int>(monsters.size());
    if (!jewelry.empty()) jewelry[0].taken = true;
    Bullet worldBullet;
    worldBullet.x = 100.0f; worldBullet.y = 50.0f;
    worldBullet.vx = 120.0f; worldBullet.dir = 1;
    bullets.push_back(worldBullet);
    Grenade worldGrenade;
    worldGrenade.x = 200.0f; worldGrenade.y = 100.0f;
    worldGrenade.vx = 10.0f; worldGrenade.vy = -5.0f;
    worldGrenade.fuse = 1.0f;
    grenades.push_back(worldGrenade);
    std::string worldPacket = mpBuildWorld();

    resetWorld(0);
    netMode = NET_CLIENT;
    netGame = true;
    score = 0;
    kills = 0;
    NetEvent worldEv;
    worldEv.type = NET_EV_PAYLOAD;
    worldEv.data = worldPacket;
    handleNetEvent(worldEv);
    bool worldOk = (score == worldScore && kills == 2 && cupsGot == worldCups &&
                    static_cast<int>(monsters.size()) == worldMonsters &&
                    !monsters.empty() && monsters[0].hp == 13 &&
                    std::fabs(monsters[0].netX - worldMonX) < 0.2f &&
                    bullets.size() == 1 && grenades.size() == 1 &&
                    !jewelry.empty() && jewelry[0].taken);
    SDL_Log("worldsync: score=%d kills=%d cups=%d/%d mon=%d/%d hp=%d "
            "bul=%d gren=%d ok=%d",
            score, kills, cupsGot, worldCups,
            static_cast<int>(monsters.size()), worldMonsters,
            monsters.empty() ? 0 : monsters[0].hp,
            static_cast<int>(bullets.size()), static_cast<int>(grenades.size()),
            worldOk ? 1 : 0);

    // Клиентский тик: объекты из снимка плавно подтягиваются и не падают.
    player.invuln = 5.0f;
    int clientTicks = static_cast<int>(monsters.size());
    for (int i = 0; i < 8; ++i) {
        updateClientMonsters(1.0f / 60.0f);
        updateBullets(1.0f / 60.0f);
        updateGrenades(1.0f / 60.0f);
    }
    bool worldTick = (static_cast<int>(monsters.size()) == clientTicks &&
                      static_cast<int>(grenades.size()) == 1 &&
                      state == ST_PLAY);
    SDL_Log("worldtick: mon=%d gren=%d state=%d ok=%d",
            static_cast<int>(monsters.size()), static_cast<int>(grenades.size()),
            state, worldTick ? 1 : 0);
    netMode = NET_OFF;
    netGame = false;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();

    bool ok = startFirstFloor && doorBasement && climbed && camOk && stepHeld &&
              stairFall && spiderOk && spiderCrawl &&
              gotCup && killScore && popupOk && jewelScore &&
              cupCheckpointOk &&
              popupRise && popupGone && lifeBonusOk &&
              oneJumpOnly && doubleJump && jumpReset &&
              spaceWhileHoldingW && shotOk && recoilOk &&
              tracerOk && bulletThrown && bulletSpeedOk && bulletKill &&
              pistolNoTurn && pistolRateOk && pistolPatrolOk && dogOnMap &&
              dogLowHitbox && dogKill &&
              diagUpOk && diagDownOk && recoilUpOk && recoilDownOk &&
              noAirShot && lookUpOk && lookDownOk &&
              lookForward && reloadOk && reloadWaitHeld && reloadStarted &&
              reloadProportional && reloadLocked &&
              reloadDone && dying && respawned && gameOver && slidesOk &&
              level2 && level2Stairs && techDecorOk && wallSlide && level3 &&
              lobbyOk && lobbyBonuses && fallDies && fallRespawns &&
              parkingSlide && level4 && bossOnMap && jeepDoor && jeepLocked &&
              platformLand && bossSpeedOk &&
              bossPanelTurn && bossWallTurn &&
              grenadeThrown && grenadeKill &&
              bossContact && bossMath && bossPellets && bossGold && jeepSlide &&
              sawmillLoaded && sawmillSize && sawmillCups && sawmillDoor &&
              sawmillSpawn && sawmillMonsters == 10 && sawmillSpiders == 0 &&
              sawmillGrenadiers == 3 && sawmillTwoFloors &&
              sawmillLadders == 0 && sawmillStairTiles == 20 &&
              grenadierStill && grenadierThrows &&
              sawmillToStation && stationLoaded && stationSize &&
              stationTwoFloors && stationPits && stationStairs &&
              stationStumps && stationMonstersOk && stationScaling &&
              stationUnderPitClear && stationNoLaddersOrTraps &&
              stationSuitcaseSpawn && stationSuitcaseFixed &&
              stationSuitcaseKill &&
              stationFallKill && stationToMansion &&
              mansionLoaded && mansionSize && mansionFloors &&
              mansionStairs && mansionCups && mansionDoor && mansionSpawn &&
              mansionMonstersOk && mansionSpidersEveryFloor &&
              mansionSuitcase && mansionScaling && mansionToRoof &&
              roofLoaded && roofSize && roofBossStats && roofPlatforms &&
              roofDoorLocked && roofGrenade4 && roofBossBreaks &&
              roofDiamonds && roofMask && roofSlide && roofWave2 &&
              roofWave3 && roofLexa && roofLexaNoResize && roofLexaDown &&
              roofCaseLocked && roofCaseCutscene && roofCaseSlide &&
              roofFinalWin &&
              menuOk && devSecretOk && netOk && worldOk && worldTick;
    SDL_Log("smoke %s", ok ? "OK" : "FAIL");
}

} // namespace kolek
