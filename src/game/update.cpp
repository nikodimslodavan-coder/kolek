#include "game/game.h"
#include "core/math.h"
#include "data/levels.h"

namespace kolek {

void Game::requestExit(ExitAction action)
{
    // Если игрок уже отменил выход из игры, второй раз не спрашиваем.
    if (action == EXIT_GAME && exitSkipPrompt && !quitRequested) {
        quitRequested = true;
        exitAction = EXIT_NONE;
        exitAccepted = false;
        return;
    }
    if (exitAction == action) return;
    exitAction = action;
    exitAccepted = false;
}

void Game::update(float dt, const Input& in)
{
    if (exitAction != EXIT_NONE) {
        // Мир и все таймеры стоят, пока игрок принимает решение.
        const ExitAction action = exitAction;
        if (in.back) {
            audio.play(SFX_MENU, 0.35f);
            if (action == EXIT_GAME) exitSkipPrompt = true;
            exitAction = EXIT_NONE;
        } else {
            if (in.menuUp || in.menuDown || in.menuLeft || in.menuRight) {
                audio.play(SFX_MENU, 0.25f);
                exitAccepted = !exitAccepted;
            }
            if (in.confirm) {
                audio.play(SFX_MENU, 0.5f);
                if (exitAccepted) {
                    if (action == EXIT_GAME) {
                        quitRequested = true;
                    } else if (netMode != NET_OFF) {
                        // Из кооператива выходим сразу и закрываем лобби,
                        // иначе клиенты остались бы с мёртвым хостом.
                        mpLeaveLobby(true);
                        titleBlink = 0;
                    } else {
                        state = ST_TITLE;
                        menuIndex = 0;
                        titleBlink = 0;
                    }
                } else if (action == EXIT_GAME) {
                    // Отмена выхода: следующий запрос закроет игру сразу.
                    exitSkipPrompt = true;
                }
                exitAction = EXIT_NONE;
            }
        }
        // Пробел подтверждения не должен превращаться в прыжок после отмены.
        jumpEdge = false;
        prevSpacePressed = in.spacePressed;
        return;
    }

    // Сеть и лобби живут вне игрового цикла: события Nearby Connections
    // приходят асинхронно и должны обрабатываться в любом состоянии.
    updateNetwork(dt);

    // Нажатие прыжка считаем один раз за реальное нажатие: главный цикл
    // переиспользует один Input для нескольких подшагов физики.
    jumpEdge = in.spacePressed && !prevSpacePressed;
    prevSpacePressed = in.spacePressed;

    timeSec += dt;
    titleBlink += dt;
    updateParticles(dt);
    updateScorePopups(dt);
    updateTracers(dt);
    shake = std::max(0.0f, shake - dt * 1.9f);
    hurtFlash = std::max(0.0f, hurtFlash - dt * 2.4f);

    if (state == ST_TITLE) {
        if (in.back) {
            requestExit(EXIT_GAME);
            return;
        }
        if (in.menuUp) {
            audio.play(SFX_MENU, 0.25f);
            menuIndex = (menuIndex + 3) % 4;
        }
        if (in.menuDown) {
            audio.play(SFX_MENU, 0.25f);
            menuIndex = (menuIndex + 1) % 4;
        }
        if (in.confirm) {
            audio.play(SFX_MENU, 0.5f);
            if (menuIndex == 0) {
                startGame();
                // Пробел, которым начали игру, не должен сразу превращаться в прыжок.
                jumpEdge = false;
                prevSpacePressed = true;
            } else if (menuIndex == 1) {
                state = ST_SETTINGS;
                settingsIndex = 0;
                settingsSlot = 0;
                bindTarget = -1;
            } else if (menuIndex == 2) {
                state = ST_MULTIPLAYER;
                mpFocus = 0;
                netStatus.clear();
                mpEndTextEdit();
            } else {
                requestExit(EXIT_GAME);
            }
        }
        return;
    }
    if (state == ST_SETTINGS) {
        const int rows = CA_COUNT + 1;
        if (bindTarget >= 0) return;
        if (in.menuUp)
            settingsIndex = (settingsIndex + rows - 1) % rows;
        if (in.menuDown)
            settingsIndex = (settingsIndex + 1) % rows;
        if (in.menuUp || in.menuDown) audio.play(SFX_MENU, 0.25f);
        if (settingsIndex < CA_COUNT) {
            if (in.menuLeft) settingsSlot = 0;
            if (in.menuRight) settingsSlot = 1;
        }
        if (in.back) {
            audio.play(SFX_MENU, 0.35f);
            state = ST_TITLE;
            menuIndex = 1;
            return;
        }
        if (in.confirm) {
            audio.play(SFX_MENU, 0.5f);
            if (settingsIndex < CA_COUNT) {
                bindTarget = settingsIndex;
                bindSlot = settingsSlot;
            } else {
                state = ST_TITLE;
                menuIndex = 1;
            }
        }
        return;
    }
    if (state == ST_MULTIPLAYER) {
        // Пока открыта клавиатура, ввод уходит в редактирование имени.
        // Нажатие любой другой кнопки завершает ввод, чтобы на телефоне
        // не приходилось искать «Готово» на клавиатуре.
        if (textEdit == 1) {
            bool otherButton = false;
            for (int b = 0; b < TB_COUNT; ++b) {
                if (b != TB_NAME && touch.pressed[b]) {
                    otherButton = true;
                    break;
                }
            }
            if (!otherButton) return;
            if (playerName.empty()) playerName = "КОЛЯН";
            mpEndTextEdit();
            netStatus.clear();
        }

        if (touch.pressed[TB_NAME]) {
            mpBeginNameEdit();
            return;
        }
        for (int i = 0; i < AVATAR_COUNT; ++i) {
            if (touch.pressed[TB_AV0 + i]) {
                avatarIndex = i;
                return;
            }
        }
        if (touch.pressed[TB_HOST]) {
            mpBeginHost();
            return;
        }
        if (touch.pressed[TB_JOIN]) {
            mpBeginJoin();
            return;
        }

        if (in.back) {
            if (netMode != NET_OFF) {
                netStop();
                netMode = NET_OFF;
                netLocalId = netHostId = 0;
                netGame = false;
                netConnecting = false;
                netPendingAction = 0;
                netHostEndpoint.clear();
                netPlayers.clear();
                netRemotes.clear();
                netChat.clear();
                chatInput.clear();
            }
            state = ST_TITLE;
            menuIndex = 2;
            netStatus.clear();
            mpEndTextEdit();
            return;
        }
        if (in.menuUp) mpFocus = (mpFocus + 2) % 3;
        if (in.menuDown) mpFocus = (mpFocus + 1) % 3;
        if (in.menuLeft)
            avatarIndex = (avatarIndex + AVATAR_COUNT - 1) % AVATAR_COUNT;
        if (in.menuRight)
            avatarIndex = (avatarIndex + 1) % AVATAR_COUNT;
        if (in.confirm) {
            if (mpFocus == 0) mpBeginNameEdit();
            else if (mpFocus == 1) mpBeginHost();
            else mpBeginJoin();
        }
        return;
    }
    if (state == ST_LOBBY) {
        // Пока открыта клавиатура чата, ввод обрабатывает главный цикл,
        // но экранная кнопка отправки должна работать и в этот момент.
        if (textEdit == 2) {
            if (touch.pressed[TB_SEND]) mpSendChat();
            return;
        }

        // Хост выбирает режим матча прямо в лобби.
        if (netMode == NET_HOST &&
            (in.menuLeft || in.menuRight || touch.pressed[TB_MODE])) {
            mpToggleMode();
            return;
        }

        if (in.back) {
            // Из лобби возвращаемся в сетевое меню, а не в главное:
            // так проще создать лобби заново или найти другое.
            mpLeaveLobby(false);
            return;
        }
        if (touch.pressed[TB_CHAT] || touch.pressed[TB_SEND] || in.confirm) {
            mpBeginChatEdit();
            return;
        }
        if (netMode == NET_HOST &&
            (touch.pressed[TB_START] || in.restart)) {
            mpStartGame();
            return;
        }
        return;
    }
    if (state == ST_LEVEL_SELECT) {
        // DEV: выбор уровня из секретной двери.
        if (in.menuUp)
            levelSelectIndex = (levelSelectIndex + LEVEL_COUNT - 1) % LEVEL_COUNT;
        if (in.menuDown)
            levelSelectIndex = (levelSelectIndex + 1) % LEVEL_COUNT;
        if (in.back) {
            secretDoorActive = false;
            state = ST_PLAY;
            return;
        }
        if (in.confirm) {
            secretDoorActive = false;
            kills = 0;
            score = 0;
            lives = START_LIVES;
            nextLifeScore = LIFE_BONUS_SCORE;
            deathTimer = 0;
            resetWorld(levelSelectIndex);
            state = ST_PLAY;
            return;
        }
        return;
    }
    if (state == ST_MASK) {
        maskTimer += dt;
        if (!roofMaskThud && maskTimer > MASK_TIME * 0.55f) {
            roofMaskThud = true;
            shake = std::max(shake, 0.35f);
        }
        if (in.confirm || in.back || maskTimer >= MASK_TIME + 0.6f) {
            beginMaskSlide();
        }
        return;
    }
    if (state == ST_CASE) {
        caseTimer += dt;
        if (in.confirm || in.back || caseTimer >= CASE_TIME + 0.6f) {
            beginCaseSlide();
        }
        return;
    }
    if (state == ST_SLIDE) {
        if (in.confirm || in.back) {
            audio.play(SFX_MENU, 0.4f);
            ++slideIndex;
            if (slideIndex >= static_cast<int>(slideTexts.size())) {
                int next = slideNextLevel;
                bool inLevel = slideInLevel;
                int resumeStage = slideResumeStage;
                slideNextLevel = -1;
                slideIndex = 0;
                slideTexts.clear();
                slideWallScene = false;
                slideInLevel = false;
                slideResumeStage = 0;
                if (inLevel) {
                    // Слайд на арене: возвращаемся в бой. После маски
                    // запускаем следующую волну, после чемодана — просто
                    // продолжаем: дверь уже открыта.
                    state = ST_PLAY;
                    if (resumeStage > 0) beginRoofStage(resumeStage);
                    spawnSparkle(player.x + player.w * 0.5f,
                                 player.y + player.h * 0.5f, 26,
                                 SDL_Color{255, 220, 130, 255});
                    shake = 0.25f;
                } else {
                    resetWorld(next);
                    spawnSparkle(player.x + player.w * 0.5f,
                                 player.y + player.h * 0.5f, 26,
                                 SDL_Color{255, 220, 130, 255});
                    shake = 0.25f;
                }
            }
        }
        return;
    }
    if (state == ST_WIN || state == ST_GAMEOVER) {
        if (in.back) {
            requestExit(EXIT_LEVEL);
            return;
        }
        if (in.restart) {
            if (netMode != NET_OFF) {
                // Кооперативный забег завершается: лобби закрывается,
                // чтобы все вернулись в меню и собрались заново.
                mpLeaveLobby(true);
                menuIndex = 0;
            } else {
                startGame();
            }
        }
        return;
    }
    if (state == ST_DYING) {
        if (in.back) {
            requestExit(EXIT_LEVEL);
            return;
        }
        updateDeath(dt);
        return;
    }
    if (in.back) {
        requestExit(EXIT_LEVEL);
        return;
    }
    if (DEV_SECRET_LEVELS && in.secretDoor)
        toggleSecretDoor();
    if (in.restart) {
        // В кооперативе локальный перезапуск сломал бы общий забег.
        if (netMode != NET_OFF) {
            mpLeaveLobby(true);
            menuIndex = 0;
        } else {
            startGame();
        }
        return;
    }

    // Сетевой DEATHMATCH живёт по своим правилам: без монстров, кубков и
    // двери, зато с фрагами, здоровьем и возрождением.
    if (netGame && mpMode == 1) {
        updateDeathmatch(dt, in);
        introTimer += dt;
        return;
    }

    updatePlayer(dt, in);
    updateWeapon(dt, in);
    updateMonsters(dt);
    updateBullets(dt);
    updateGrenades(dt);
    updateSuitcases(dt);
    checkPickups();
    checkLifeBonus();
    if (checkRoofStages()) return;
    checkDoor(dt);

    // В вестибюле под полом — тёмная шахта, а на вокзале под путями —
    // глухой тоннель. Упал в пропасть, значит погиб.
    if ((levelIndex == 2 || levelIndex == 5) &&
        player.y > (lvl.h - 4) * TILE) {
        player.invuln = 0;
        killPlayer(DEATH_FALL);
    }
    updateCamera(dt);

    // DEV: вход в секретную дверь открывает выбор уровня.
    if (DEV_SECRET_LEVELS && secretDoorActive &&
        overlapRect(player.x, player.y, player.w, player.h,
                    secretDoor.x, secretDoor.y, secretDoor.w, secretDoor.h)) {
        secretDoorActive = false;
        levelSelectIndex = levelIndex;
        state = ST_LEVEL_SELECT;
        return;
    }

    introTimer += dt;
}

namespace {
// Чемоданы падают только в этих точках вокзала, а не над Коляном.
// Восемь мест на платформе и три — на путях.
const int kPlatformSuitcaseTiles[] = { 26, 36, 52, 66, 80, 96, 108, 134 };
const int kRailSuitcaseTiles[] = { 40, 76, 112 };

// В особняке чемоданы падают только на 2-м и 5-м этажах.
struct MansionSuitcaseSpot { int tx; int floorRow; };
const MansionSuitcaseSpot kMansionSuitcaseSpots[] = {
    { 14, 48 }, { 36, 48 }, { 58, 48 },
    { 14, 18 }, { 36, 18 }, { 58, 18 }
};
} // namespace

void Game::spawnFallingSuitcase()
{
    Suitcase s;
    s.w = 13.0f;
    s.h = 10.0f;

    bool onPlatform = (player.y + player.h) <= 9 * TILE + 4.0f;
    const int* spots = onPlatform ? kPlatformSuitcaseTiles
                                  : kRailSuitcaseTiles;
    const int count = onPlatform
        ? static_cast<int>(sizeof(kPlatformSuitcaseTiles) /
                           sizeof(kPlatformSuitcaseTiles[0]))
        : static_cast<int>(sizeof(kRailSuitcaseTiles) /
                           sizeof(kRailSuitcaseTiles[0]));
    int tx = spots[suitcaseSpot % count];
    ++suitcaseSpot;

    s.x = tx * 16.0f + (16.0f - s.w) * 0.5f;
    // На платформе чемодан летит от потолка зала, на путях — из-под
    // платформы, чтобы не застревать в её бетонном полу.
    s.y = onPlatform ? 16.0f : 10 * TILE + 1.0f;
    s.vy = 30.0f;
    suitcases.push_back(s);
}

void Game::spawnMansionSuitcase()
{
    Suitcase s;
    s.w = 13.0f;
    s.h = 10.0f;

    const int count = static_cast<int>(sizeof(kMansionSuitcaseSpots) /
                                       sizeof(kMansionSuitcaseSpots[0]));
    const MansionSuitcaseSpot& spot =
        kMansionSuitcaseSpots[suitcaseSpot % count];
    ++suitcaseSpot;

    s.x = spot.tx * 16.0f + (16.0f - s.w) * 0.5f;
    // Чемодан появляется под перекрытием — на ряд ниже пола верхнего этажа,
    // чтобы не застрять в твёрдом тайле, и падает до пола своего этажа.
    s.y = (spot.floorRow - 9) * 16.0f + 1.0f;
    s.vy = 30.0f;
    suitcases.push_back(s);
}

void Game::updateSuitcases(float dt)
{
    if (state == ST_PLAY && levelIndex == 5) {
        suitcaseTimer += dt;
        while (suitcaseTimer >= 4.0f) {
            suitcaseTimer -= 4.0f;
            spawnFallingSuitcase();
        }
    } else if (state == ST_PLAY && levelIndex == 6) {
        suitcaseTimer += dt;
        while (suitcaseTimer >= MANSION_SUITCASE_INTERVAL) {
            suitcaseTimer -= MANSION_SUITCASE_INTERVAL;
            spawnMansionSuitcase();
        }
    }

    for (size_t i = 0; i < suitcases.size();) {
        Suitcase& s = suitcases[i];
        s.vy = std::min(s.vy + GRAVITY * 0.9f * dt, 640.0f);
        s.y += s.vy * dt;
        s.spin += dt * 7.0f;

        bool landed = lvl.solidRect(s.x + 2.0f, s.y + s.h,
                                    s.w - 4.0f, 1.5f) ||
                      lvl.stepRect(s.x + 2.0f, s.y + s.h,
                                   s.w - 4.0f, 1.5f);

        if (state == ST_PLAY && player.invuln <= 0.0f &&
            overlapRect(player.x + 1.0f, player.y + 3.0f,
                        player.w - 2.0f, player.h - 5.0f,
                        s.x + 1.0f, s.y + 1.0f,
                        s.w - 2.0f, s.h - 1.0f)) {
            player.invuln = 0.0f;
            killPlayer(DEATH_SUITCASE);
            suitcases.erase(suitcases.begin() + static_cast<long>(i));
            break;
        }

        if (landed || s.y > lvl.h * TILE) {
            spawnDust(s.x + s.w * 0.5f, s.y + s.h, 8,
                      SDL_Color{186, 158, 118, 190});
            suitcases.erase(suitcases.begin() + static_cast<long>(i));
            continue;
        }
        ++i;
    }
}

} // namespace kolek
