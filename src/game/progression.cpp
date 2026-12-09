#include "game/game.h"
#include "core/math.h"
#include "data/levels.h"

namespace kolek {

void Game::takeCup(int index, bool local)
{
    if (index < 0 || index >= static_cast<int>(cups.size())) return;
    CupItem& c = cups[index];
    if (c.taken) return;

    c.taken = true;
    ++cupsGot;
    score += CUP_SCORE;
    audio.play(SFX_PICKUP, 0.85f);
    addScorePopup(CUP_SCORE, SDL_Color{255, 226, 140, 255});
    if (c.ty >= 0 && c.ty < lvl.h && c.tx >= 0 && c.tx < lvl.w)
        lvl.rows[c.ty][c.tx] = '.';
    float cx = c.tx * 16.0f + 8.0f;
    float cy = c.ty * 16.0f + 8.0f;
    spawnSparkle(cx, cy, 18, SDL_Color{255, 220, 110, 255});
    spawnSparkle(cx, cy, 8, SDL_Color{255, 250, 220, 255});

    if (local) {
        // Чекпоинт — место взятого кубка. Ищем пол под кубком, чтобы
        // Колян после смерти встал на твёрдую поверхность.
        int floorRow = c.ty + 1;
        while (floorRow < lvl.h && !lvl.solid(c.tx, floorRow)) ++floorRow;
        float cpx = c.tx * TILE + 3.0f;
        float cpy = ((floorRow < lvl.h) ? floorRow * TILE
                                        : (c.ty + 1) * TILE) - PLAYER_H;
        checkpoint = RectF{cpx, cpy, player.w, player.h};
        mpSendCup(index);
    }
}

void Game::checkLifeBonus()
{
    // За каждые 10000 очков — одна дополнительная жизнь. Порог храним
    // отдельно от score, чтобы жизни не выдавались повторно.
    while (score >= nextLifeScore) {
        ++lives;
        nextLifeScore += LIFE_BONUS_SCORE;
        addLifePopup();
    }
}

void Game::checkPickups()
{
    // Кубки: +1000 очков и один замок на двери. В кооперативе кубок
    // засчитывается всей команде: локальный игрок сообщает о находке,
    // а остальные получают CUP по сети.
    for (int i = 0; i < static_cast<int>(cups.size()); ++i) {
        CupItem& c = cups[i];
        if (c.taken) continue;
        RectF cr{c.tx * 16.0f + 2.0f, c.ty * 16.0f + 3.0f, 12.0f, 11.0f};
        if (overlapRect(player.x, player.y, player.w, player.h,
                        cr.x, cr.y, cr.w, cr.h)) {
            takeCup(i, true);
        }
    }

    // Украшения: 200, 400 или 600 очков. Взятое украшение не удаляем из
    // вектора — индексы должны совпадать с маской в сетевом снимке мира.
    for (int i = 0; i < static_cast<int>(jewelry.size()); ++i) {
        Jewel& jw = jewelry[i];
        if (jw.taken) continue;
        // Чемодан Лёхи поднимается последним: пока на арене остаются
        // несобранные бриллианты или украшения, он лежит на месте.
        if (jw.type == 5) {
            bool lootLeft = false;
            for (int j = 0; j < static_cast<int>(jewelry.size()); ++j) {
                if (j != i && !jewelry[j].taken) {
                    lootLeft = true;
                    break;
                }
            }
            if (lootLeft) continue;
        }
        if (overlapRect(player.x, player.y, player.w, player.h,
                        jw.x - 2.0f, jw.y - 2.0f, 15.0f, 14.0f)) {
            jw.taken = true;
            audio.play(SFX_PICKUP, 0.7f);
            if (jw.type == 5) {
                // Чемодан не даёт очков: он запускает финальную сцену с
                // деньгами и слайд от братвы.
                SDL_Color glint{150, 220, 130, 255};
                spawnSparkle(jw.x + 5.0f, jw.y + 5.0f, 18, glint);
                if (netMode == NET_CLIENT) mpSendJewel(i);
                beginCaseCutscene();
                return;
            }
            score += JEWEL_SCORE[jw.type];
            SDL_Color glint = (jw.type == 0) ? SDL_Color{170, 220, 255, 255}
                            : (jw.type == 1) ? SDL_Color{140, 255, 170, 255}
                            : (jw.type == 2) ? SDL_Color{255, 215, 120, 255}
                            : (jw.type == 3) ? SDL_Color{150, 230, 255, 255}
                                             : SDL_Color{255, 210, 90, 255};
            addScorePopup(JEWEL_SCORE[jw.type], glint);
            spawnSparkle(jw.x + 5.0f, jw.y + 5.0f, 14, glint);
            if (netMode == NET_CLIENT) mpSendJewel(i);
        }
    }
}

void Game::checkDoor(float dt)
{
    if (door.w <= 0) return;
    // Джип на парковке и дверь на крыше открыты только после победы над боссом.
    if ((levelIndex == 3 || levelIndex == 7) && !bossDefeated) {
        winDelay = 0;
        return;
    }
    bool inDoor = overlapRect(player.x, player.y, player.w, player.h,
                              door.x + 4.0f, door.y, door.w - 8.0f, door.h);
    if (!inDoor) {
        winDelay = std::max(0.0f, winDelay - dt * 2.0f);
        return;
    }
    if (cupsGot < static_cast<int>(cups.size())) {
        winDelay = 0;
        return;
    }
    winDelay += dt;
    if (winDelay > 0.8f) {
        winDelay = 0;
        audio.play(SFX_DOOR, 0.9f);
        if (netMode == NET_CLIENT) {
            // Клиент не переключает уровень сам: он просит хоста открыть
            // дверь и повторяет запрос, пока не придёт ADVANCE. Повтор
            // страхует от потери пакета, хост лишние DOOR игнорирует.
            netSendHost("DOOR|" + std::to_string(levelIndex));
        } else {
            advanceLevel();
        }
    }
}

void Game::advanceLevel()
{
    if (levelIndex + 1 < LEVEL_COUNT) {
        int next = levelIndex + 1;
        if (netMode == NET_HOST) {
            // Хост — единственный, кто решает, что дверь открыта. Новое
            // зерно уходит клиентам вместе с номером следующего уровня,
            // чтобы украшения и монстры совпали на всех устройствах.
            uint32_t nextSeed =
                (netSeed * 1664525u + 1013904223u) ^ SDL_GetTicks();
            netSeed = nextSeed;
            rngState = nextSeed;
            netBroadcast("ADVANCE|" + std::to_string(next) + "|" +
                         std::to_string(nextSeed));
        }
        beginSlides(next);
    } else {
        if (netMode == NET_HOST) netBroadcast("WIN");
        spawnSparkle(door.x + door.w * 0.5f, door.y + door.h * 0.5f, 40,
                     SDL_Color{255, 225, 130, 255});
        state = ST_WIN;
        spawnConfetti();
    }
}

void Game::beginSlides(int nextLevel)
{
    slideTexts.clear();
    slideIndex = 0;
    slideNextLevel = nextLevel;
    slideWallScene = false;
    slideInLevel = false;
    slideResumeStage = 0;

    // Между первым и вторым этажом — короткая сцена с Лёхой.
    if (levelIndex == 0 && nextLevel == 1) {
        slideTexts.push_back("КОЛЯН. ЛЁХА ТЕБЯ КИНУЛ");
        slideTexts.push_back("ЭТО СОМНИТЕЛЬНЫЕ АППАРТАМЕНТЫ, НАЙДИ ВЫХОД НАРУЖУ");
    }

    // После технического этажа — стена у лифта, на которой Лёха оставил
    // свой след. Слайд рисуется как кадр с надписью, а не как текст.
    if (levelIndex == 1 && nextLevel == 2) {
        slideWallScene = true;
        slideTexts.push_back("ЛЁХА БЫЛ ЗДЕСЬ");
    }

    // Перед парковкой — кадр с джипом Лёхиного водилы.
    if (levelIndex == 2 && nextLevel == 3) {
        slideTexts.push_back("ТАЧКА ЛЁХИНОГО ВОДИЛЫ НА ПАРКОВКЕ");
    }

    // После джипа — записка из бардачка и дорога на лесопилку.
    if (levelIndex == 3 && nextLevel == 4) {
        slideTexts.push_back("В БАРДАЧКЕ ЛЕЖИТ ЗАПИСКА С АДРЕСОМ ЛЕСОПИЛКИ");
        slideTexts.push_back("ТЕПЕРЬ ТО ТЫ ЗА ВСЁ ОТВЕТИШЬ, АЛЕКСЕЙ!");
    }

    // С лесопилки след ведёт на заброшенный вокзал.
    if (levelIndex == 4 && nextLevel == 5) {
        slideTexts.push_back("НА ЛЕСОПИЛКЕ НАШЛАСЬ СТАРАЯ КВИТАНЦИЯ НА ПОЕЗД");
        slideTexts.push_back("ЛЁХА ЖДЁТ НА ЗАБРОШЕННОМ ВОКЗАЛЕ");
    }

    // После вокзала одна дорога ведёт к заброшенному особняку.
    if (levelIndex == 5 && nextLevel == 6) {
        slideTexts.push_back("ОТСЮДА ОДНА ДОРОГА, ДО ЗАБРОШЕННОГО ОСОБНЯКА");
        slideTexts.push_back("БОЛЬШЕ БЕЖАТЬ НЕКУДА");
    }

    // На крыше особняка Коляна ждёт последний бой с гигантом с парковки.
    if (levelIndex == 6 && nextLevel == 7) {
        slideTexts.push_back("НАКОНЕЦ-ТО! ПОПАЛСЯ!!!");
        slideTexts.push_back("ЭТО ЕЩЁ ЧТО ТАКОЕ???");
    }

    if (slideTexts.empty()) {
        // Для переходов без слайдов — сразу следующий уровень.
        int next = slideNextLevel;
        slideNextLevel = -1;
        resetWorld(next);
        spawnSparkle(player.x + player.w * 0.5f, player.y + player.h * 0.5f, 26,
                     SDL_Color{255, 220, 130, 255});
        shake = 0.25f;
    } else {
        state = ST_SLIDE;
    }
}

void Game::toggleSecretDoor()
{
    if (!DEV_SECRET_LEVELS) return;

    // Повторное Ctrl+R убирает дверь.
    if (secretDoorActive) {
        secretDoorActive = false;
        return;
    }

    auto support = [&](int tx, int ty) {
        return lvl.solid(tx, ty) || lvl.stepTile(tx, ty);
    };

    int dir = (player.facing >= 0) ? 1 : -1;
    int baseTx = static_cast<int>((player.x + player.w * 0.5f) / TILE);
    int feetRow = static_cast<int>((player.y + player.h + 1.0f) / TILE);
    feetRow = std::max(0, std::min(feetRow, lvl.h - 1));

    bool placed = false;
    for (int d = 2; d <= 6 && !placed; ++d) {
        int tx = baseTx + dir * d;
        if (tx <= 0 || tx >= lvl.w - 1) continue;

        int fy = feetRow;
        while (fy < lvl.h && !support(tx, fy)) ++fy;
        if (fy >= lvl.h) continue;

        bool clear = true;
        for (int k = 1; k <= 3; ++k)
            if (fy - k < 0 || support(tx, fy - k)) clear = false;
        if (!clear) continue;

        secretDoor = RectF{static_cast<float>(tx * TILE),
                           static_cast<float>((fy - 3) * TILE),
                           static_cast<float>(TILE), static_cast<float>(3 * TILE)};
        placed = true;
    }

    if (!placed) {
        // Если впереди стена или обрыв — ставим дверь прямо перед Коляном.
        float x = player.x + player.w * 0.5f + dir * 28.0f - 8.0f;
        float y = player.y + player.h - 3 * TILE;
        secretDoor = RectF{x, y, TILE, 3 * TILE};
    }

    secretDoorActive = true;
    spawnSparkle(secretDoor.x + secretDoor.w * 0.5f,
                 secretDoor.y + secretDoor.h * 0.5f, 18,
                 SDL_Color{90, 230, 245, 255});
    shake = std::max(shake, 0.12f);
    SDL_Log("devdoor: spawned at %.0f,%.0f level=%d", secretDoor.x,
            secretDoor.y, levelIndex + 1);
}

void Game::respawnPlayer()
{
    player.x = checkpoint.x;
    player.y = checkpoint.y;
    player.vx = player.vy = 0;
    player.climbing = false;
    player.grounded = false;
    player.invuln = 1.6f;
    player.hurt = 0;
    player.airJumps = 1;
    player.lookY = 0;
    grenades.clear();
    snapCamera();
}

void Game::killPlayer(int cause)
{
    if (state != ST_PLAY || player.invuln > 0) return;

    --lives;
    deathCause = cause;
    deathTimer = 0;
    state = ST_DYING;
    audio.play(SFX_DEATH, 0.9f);

    player.vx = player.vy = 0;
    shake = 0.8f;
    hurtFlash = 0.9f;
    SDL_Color blood = (cause == DEATH_DOBERMAN) ? SDL_Color{130, 26, 32, 255}
                    : (cause == DEATH_GRENADE)  ? SDL_Color{180, 120, 70, 255}
                    : (cause == DEATH_SUITCASE) ? SDL_Color{148, 104, 66, 255}
                    : (cause == DEATH_FALL)     ? SDL_Color{120, 108, 96, 255}
                                                : SDL_Color{210, 70, 70, 255};
    spawnSparkle(player.x + player.w * 0.5f, player.y + player.h * 0.5f, 22, blood);
    bullets.clear();
}

void Game::updateDeath(float dt)
{
    deathTimer += dt;
    if (deathTimer < DEATH_TIME) return;

    if (lives > 0) {
        respawnPlayer();
        mag = MAG_SIZE;
        reloading = false;
        shootCd = standStill = muzzle = gunKick = 0;
        reloadTimer = 0;
        reloadDuration = RELOAD_FULL;
        prevSpacePressed = false;
        jumpEdge = false;
        introTimer = 20.0f;
        state = ST_PLAY;
        spawnSparkle(player.x + player.w * 0.5f, player.y + player.h * 0.5f, 14,
                     SDL_Color{130, 200, 255, 255});
    } else {
        state = ST_GAMEOVER;
        grenades.clear();
        spawnSparkle(player.x + player.w * 0.5f, player.y + player.h * 0.5f, 20,
                     SDL_Color{90, 20, 30, 255});
    }
}

} // namespace kolek
