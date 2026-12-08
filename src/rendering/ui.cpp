#include "game/game.h"
#include "core/math.h"
#include "rendering/font.h"
#include "data/levels.h"

namespace kolek {

void Game::drawHUD()
{
    const bool bossLevel = (levelIndex == 3 || levelIndex == 7);
    const bool roofLevel = (levelIndex == 7);
    const bool sawmillLevel = (levelIndex == 4);
    const bool stationLevel = (levelIndex == 5);
    const bool mansionLevel = (levelIndex == 6);
    const bool dmMode = (netGame && mpMode == 1);
    const bool dmRifle = dmMode && dmWeapon == 1;

    if (dmMode) {
        // Слева — здоровье и броня, в центре — фраги, справа — патроны.
        SDL_Rect hpPanel{4, 4, 140, 17};
        SDL_SetRenderDrawColor(ren, 10, 8, 12, 155);
        SDL_RenderFillRect(ren, &hpPanel);
        float hk = clampf(static_cast<float>(dmHp) / DM_HP, 0.0f, 1.0f);
        SDL_SetRenderDrawColor(ren, static_cast<Uint8>(150 + 70 * (1 - hk)),
                               static_cast<Uint8>(46 + 80 * hk), 56, 210);
        SDL_RenderDrawRect(ren, &hpPanel);
        pixfont::drawText(ren, 9, 9, "HP", 1,
                          SDL_Color{240, 210, 190, 255}, false);
        SDL_Rect barBg{28, 8, 54, 6};
        SDL_SetRenderDrawColor(ren, 40, 18, 22, 235);
        SDL_RenderFillRect(ren, &barBg);
        SDL_SetRenderDrawColor(ren, static_cast<Uint8>(60 + 160 * hk),
                               static_cast<Uint8>(30 + 120 * hk), 62, 255);
        SDL_Rect bar{28, 8, static_cast<int>(54 * hk), 6};
        SDL_RenderFillRect(ren, &bar);
        SDL_SetRenderDrawColor(ren, 120, 84, 84, 180);
        SDL_RenderDrawRect(ren, &barBg);
        pixfont::drawText(ren, 87, 9, std::to_string(std::max(0, dmHp)), 1,
                          SDL_Color{255, 226, 206, 255}, false);

        // Бронежилет: синий щит и остаток прочности.
        int ax = 106;
        SDL_Color ac = dmArmor > 0 ? SDL_Color{92, 146, 218, 255}
                                   : SDL_Color{68, 60, 64, 220};
        fillTriangle(ax, 7, ax + 4, 8, ax + 4, 15, ac);
        fillTriangle(ax + 8, 7, ax + 4, 8, ax + 4, 15, ac);
        SDL_SetRenderDrawColor(ren, 20, 26, 38, 220);
        SDL_Rect slit{ax + 3, 9, 2, 4};
        SDL_RenderFillRect(ren, &slit);
        pixfont::drawText(ren, ax + 11, 9, std::to_string(dmArmor), 1,
                          dmArmor > 0 ? SDL_Color{196, 224, 255, 255}
                                      : SDL_Color{130, 124, 120, 220}, false);
    } else if (bossLevel) {
        // На парковке вместо кубков — полоса здоровья босса.
        int bossHp = 0, bossMax = BOSS_HP;
        bool hasBoss = false, bossLexa = false;
        for (const Monster& bm : monsters) {
            if (bm.type == 4 && !bm.dead) {
                bossHp = bm.hp;
                bossMax = bm.maxHp;
                hasBoss = true;
                bossLexa = bm.lexa;
                break;
            }
        }

        if (hasBoss) {
            SDL_Rect panel{4, 4, 128, 17};
            SDL_SetRenderDrawColor(ren, 16, 8, 12, 155);
            SDL_RenderFillRect(ren, &panel);
            SDL_SetRenderDrawColor(ren, 176, 66, 64, 205);
            SDL_RenderDrawRect(ren, &panel);

            // Крошечная злая голова босса.
            SDL_SetRenderDrawColor(ren, 214, 168, 132, 255);
            SDL_Rect bhead{7, 7, 10, 9};
            SDL_RenderFillRect(ren, &bhead);
            SDL_SetRenderDrawColor(ren, 32, 30, 36, 255);
            SDL_Rect bcap{6, 5, 12, 3};
            SDL_RenderFillRect(ren, &bcap);
            SDL_SetRenderDrawColor(ren, 244, 66, 58, 255);
            SDL_Rect beye{9, 9, 2, 2};
            SDL_Rect beye2{13, 9, 2, 2};
            SDL_RenderFillRect(ren, &beye);
            SDL_RenderFillRect(ren, &beye2);

            pixfont::drawText(ren, 21, 9, bossLexa ? "ЛЁХА" : "БОСС", 1,
                              SDL_Color{240, 196, 150, 255}, false);

            SDL_SetRenderDrawColor(ren, 88, 48, 48, 180);
            SDL_RenderDrawLine(ren, 55, 7, 55, 17);

            float k = (bossMax > 0)
                          ? clampf(static_cast<float>(bossHp) /
                                       static_cast<float>(bossMax), 0.0f, 1.0f)
                          : 0.0f;
            SDL_SetRenderDrawColor(ren, 40, 22, 24, 230);
            SDL_Rect barBg{60, 8, 40, 6};
            SDL_RenderFillRect(ren, &barBg);
            SDL_SetRenderDrawColor(ren, static_cast<Uint8>(196 + 40 * k), 58, 62, 255);
            SDL_Rect bar{60, 8, static_cast<int>(40.0f * k), 6};
            SDL_RenderFillRect(ren, &bar);
            SDL_SetRenderDrawColor(ren, 120, 92, 92, 160);
            SDL_RenderDrawRect(ren, &barBg);

            std::string hpText = std::to_string(std::max(0, bossHp));
            pixfont::drawText(ren, 104, 9, hpText, 1,
                              SDL_Color{255, 220, 206, 255}, false);
        }

        // Очки — рядом, отдельной узкой панелью.
        SDL_Rect scorePanel{136, 4, 60, 17};
        SDL_SetRenderDrawColor(ren, 10, 8, 12, 145);
        SDL_RenderFillRect(ren, &scorePanel);
        SDL_SetRenderDrawColor(ren, 106, 86, 52, 200);
        SDL_RenderDrawRect(ren, &scorePanel);
        fillTriangle(144, 7, 147, 11, 144, 15, SDL_Color{255, 205, 80, 255});
        fillTriangle(144, 7, 141, 11, 144, 15, SDL_Color{255, 232, 160, 255});
        pixfont::drawText(ren, 151, 9, std::to_string(score), 1,
                          SDL_Color{255, 234, 172, 255}, false);

        // Между боссами на крыше показываем номер этапа и остаток волны.
        if (roofLevel && !hasBoss && !bossDefeated) {
            int alive = 0;
            for (const Monster& bm : monsters)
                if (!bm.dead) ++alive;
            std::string stageText = "ЭТАП " + std::to_string(roofStage) +
                                    "/4   ОСТАЛОСЬ: " + std::to_string(alive);
            pixfont::drawTextCentered(ren, VIEW_W / 2, 26, stageText, 1,
                                      SDL_Color{255, 214, 130, 235});
        }

        // После победы над боссом путь лежит к джипу.
        if (bossDefeated) {
            float pulse = 0.5f + 0.5f * std::sin(timeSec * 5.0f);
            pixfont::drawTextCentered(
                ren, VIEW_W / 2, 26, roofLevel ? "К ДВЕРИ!" : "К ДЖИПУ!", 1,
                SDL_Color{255, 214, 130,
                          static_cast<Uint8>(170 + 70 * pulse)});
        }
    } else {
        // Верхний левый блок: кубки и очки в одной тонкой рамке.
        bool allCups = cupsGot >= static_cast<int>(cups.size());
        float pulse = allCups ? (0.5f + 0.5f * std::sin(timeSec * 4.5f)) : 0.0f;
        SDL_Rect panel{4, 4, 100, 17};
        SDL_SetRenderDrawColor(ren, 10, 8, 12, 145);
        SDL_RenderFillRect(ren, &panel);
        SDL_SetRenderDrawColor(ren,
                               allCups ? static_cast<Uint8>(160 + pulse * 60) : 110,
                               allCups ? static_cast<Uint8>(126 + pulse * 50) : 86,
                               allCups ? static_cast<Uint8>(58 + pulse * 40) : 48, 200);
        SDL_RenderDrawRect(ren, &panel);

        drawCupIcon(6, 7, std::sin(timeSec * 2.5f) * (allCups ? 1.0f : 0.4f));
        std::string cupText = std::to_string(cupsGot) + "/" + std::to_string(cups.size());
        pixfont::drawText(ren, 21, 9, cupText, 1,
                          allCups ? SDL_Color{255, 224, 120, 255}
                                  : SDL_Color{236, 226, 206, 255}, false);

        SDL_SetRenderDrawColor(ren, 88, 70, 42, 180);
        SDL_RenderDrawLine(ren, 42, 7, 42, 17);

        // Маленькая монетка и счёт.
        fillTriangle(49, 7, 52, 11, 49, 15, SDL_Color{255, 205, 80, 255});
        fillTriangle(49, 7, 46, 11, 49, 15, SDL_Color{255, 232, 160, 255});
        pixfont::drawText(ren, 56, 9, std::to_string(score), 1,
                          SDL_Color{255, 234, 172, 255}, false);
    }

    // Сердца вверху по центру, без рамки. В DEATHMATCH вместо них — фраги.
    if (dmMode) {
        std::string fragText = "ФРАГИ " + std::to_string(dmFrags) + "/" +
                               std::to_string(DM_FRAG_LIMIT);
        pixfont::drawTextCentered(ren, VIEW_W / 2, 7, fragText, 1,
                                  dmFrags + 3 >= DM_FRAG_LIMIT
                                      ? SDL_Color{255, 120, 90, 255}
                                      : SDL_Color{255, 222, 150, 245});
    } else {
        int heartShown = std::min(8, std::max(START_LIVES, lives));
        int heartCenterX = VIEW_W / 2 - 4;
        for (int i = 0; i < heartShown; ++i) {
            int cx = heartCenterX - (heartShown - 1) * 6 + i * 12;
            int cy = 7;
            SDL_Color hc = (i < lives) ? SDL_Color{232, 66, 72, 255}
                                       : SDL_Color{74, 52, 56, 210};
            fillCircle(cx - 2, cy, 2, hc);
            fillCircle(cx + 2, cy, 2, hc);
            fillTriangle(cx - 4, cy, cx + 4, cy, cx, cy + 4, hc);
            if (i < lives) {
                SDL_SetRenderDrawColor(ren, 255, 152, 152, 170);
                SDL_Rect shine{cx - 2, cy - 2, 2, 1};
                SDL_RenderFillRect(ren, &shine);
            }
        }
    }
    std::string floorText = dmMode
        ? "КРЫША - DEATHMATCH"
        : roofLevel
        ? "КРЫША ОСОБНЯКА"
        : bossLevel
        ? "ПАРКОВКА"
        : sawmillLevel
              ? "ЛЕСОПИЛКА"
              : stationLevel
                    ? "ВОКЗАЛ"
                    : mansionLevel
                          ? "ОСОБНЯК"
                          : "ЭТАЖ " + std::to_string(levelIndex + 1) + "/" +
                                std::to_string(LEVEL_COUNT);
    pixfont::drawTextCentered(ren, VIEW_W / 2, dmMode ? 17 : 13, floorText, 1,
                              SDL_Color{214, 204, 184, 220}, false);

    // Патроны: крошечная пиктограмма, число и гильзы.
    bool lowAmmo = (mag == 0);
    SDL_Rect ammoPanel{VIEW_W - 92, 4, 88, 17};
    SDL_SetRenderDrawColor(ren, 10, 8, 12, 145);
    SDL_RenderFillRect(ren, &ammoPanel);
    SDL_SetRenderDrawColor(ren, lowAmmo ? 200 : 106, lowAmmo ? 92 : 86,
                           lowAmmo ? 70 : 52, 200);
    SDL_RenderDrawRect(ren, &ammoPanel);

    {
        int ix = ammoPanel.x + 4;
        int iy = ammoPanel.y + 4;
        if (dmRifle) {
            // Автомат: длинный ствол, приклад и магазин.
            SDL_SetRenderDrawColor(ren, 96, 64, 36, 255);
            SDL_Rect stock{ix, iy + 4, 4, 4};
            SDL_RenderFillRect(ren, &stock);
            SDL_SetRenderDrawColor(ren, 74, 78, 88, 255);
            SDL_Rect body{ix + 3, iy + 3, 11, 4};
            SDL_RenderFillRect(ren, &body);
            SDL_SetRenderDrawColor(ren, 150, 156, 168, 255);
            SDL_Rect barrel{ix + 13, iy + 4, 8, 2};
            SDL_RenderFillRect(ren, &barrel);
            SDL_SetRenderDrawColor(ren, 92, 60, 34, 255);
            SDL_Rect grip{ix + 8, iy + 7, 3, 3};
            SDL_RenderFillRect(ren, &grip);
        } else {
            SDL_SetRenderDrawColor(ren, 104, 68, 36, 255);
            SDL_Rect stock{ix, iy + 3, 4, 4};
            SDL_RenderFillRect(ren, &stock);
            SDL_SetRenderDrawColor(ren, 70, 74, 84, 255);
            SDL_Rect body{ix + 3, iy + 3, 10, 3};
            SDL_RenderFillRect(ren, &body);
            SDL_SetRenderDrawColor(ren, 140, 146, 158, 255);
            SDL_Rect barrel{ix + 12, iy + 3, 5, 2};
            SDL_RenderFillRect(ren, &barrel);
            SDL_SetRenderDrawColor(ren, 120, 82, 44, 255);
            SDL_Rect pump{ix + 8, iy + 6, 4, 2};
            SDL_RenderFillRect(ren, &pump);
        }
    }

    int magCap = weaponMagSize();
    std::string ammoText = std::to_string(mag) + "/" + std::to_string(magCap);
    pixfont::drawText(ren, ammoPanel.x + 24, 9, ammoText, 1,
                      lowAmmo ? SDL_Color{230, 120, 90, 255}
                              : SDL_Color{245, 235, 215, 255}, false);

    if (dmRifle) {
        // У автомата 30 патронов: показываем не гильзы, а полосу магазина.
        float ak = magCap > 0 ? clampf(static_cast<float>(mag) / magCap, 0.0f, 1.0f)
                              : 0.0f;
        SDL_SetRenderDrawColor(ren, 52, 44, 36, 230);
        SDL_Rect bg{ammoPanel.x + 58, ammoPanel.y + 6, 26, 5};
        SDL_RenderFillRect(ren, &bg);
        SDL_SetRenderDrawColor(ren, 222, 172, 74, 255);
        SDL_Rect fill{ammoPanel.x + 58, ammoPanel.y + 6,
                      static_cast<int>(26 * ak), 5};
        SDL_RenderFillRect(ren, &fill);
        SDL_SetRenderDrawColor(ren, 120, 88, 54, 220);
        SDL_RenderDrawRect(ren, &bg);
    } else {
        for (int i = 0; i < MAG_SIZE; ++i) {
            int px = ammoPanel.x + 46 + i * 5;
            int py = ammoPanel.y + 5;
            if (i < mag) {
                SDL_SetRenderDrawColor(ren, 222, 172, 74, 255);
                SDL_Rect shell{px, py, 3, 7};
                SDL_RenderFillRect(ren, &shell);
                SDL_SetRenderDrawColor(ren, 255, 214, 120, 255);
                SDL_Rect tip{px, py, 3, 2};
                SDL_RenderFillRect(ren, &tip);
            } else {
                SDL_SetRenderDrawColor(ren, 70, 58, 46, 220);
                SDL_Rect shell{px, py, 3, 7};
                SDL_RenderDrawRect(ren, &shell);
            }
        }
    }

    if (reloading) {
        float k = reloadDuration > 0.001f
                      ? clampf(1.0f - reloadTimer / reloadDuration, 0.0f, 1.0f)
                      : 1.0f;
        SDL_SetRenderDrawColor(ren, 58, 44, 30, 210);
        SDL_Rect barBg{ammoPanel.x + 4, ammoPanel.y + 13, 80, 2};
        SDL_RenderFillRect(ren, &barBg);
        SDL_SetRenderDrawColor(ren, 240, 190, 90, 255);
        SDL_Rect bar{ammoPanel.x + 4, ammoPanel.y + 13,
                     static_cast<int>(80 * k), 2};
        SDL_RenderFillRect(ren, &bar);
    }

    // Таблица фрагов DEATHMATCH: справа, под патронами.
    if (dmMode) {
        int rows = netPlayers.empty() ? 1 : static_cast<int>(netPlayers.size());
        SDL_Rect sb{VIEW_W - 144, 25, 140, 12 + rows * 10};
        SDL_SetRenderDrawColor(ren, 10, 8, 12, 190);
        SDL_RenderFillRect(ren, &sb);
        SDL_SetRenderDrawColor(ren, 168, 62, 62, 200);
        SDL_RenderDrawRect(ren, &sb);
        pixfont::drawText(ren, sb.x + 5, sb.y + 3, "DEATHMATCH", 1,
                          SDL_Color{255, 200, 140, 255}, false);
        int y = sb.y + 13;
        auto scoreRow = [&](const std::string& name, int frags, bool local) {
            if (local) {
                SDL_SetRenderDrawColor(ren, 72, 34, 30, 200);
                SDL_Rect hl{sb.x + 2, y - 1, sb.w - 4, 9};
                SDL_RenderFillRect(ren, &hl);
            }
            pixfont::drawText(ren, sb.x + 5, y, pixfont::utf8Prefix(name, 9), 1,
                              local ? SDL_Color{255, 232, 160, 255}
                                    : SDL_Color{220, 208, 190, 240}, false);
            std::string fr = std::to_string(frags);
            int tw = pixfont::textWidth(fr, 1);
            pixfont::drawText(ren, sb.x + sb.w - 6 - tw, y, fr, 1,
                              frags >= DM_FRAG_LIMIT
                                  ? SDL_Color{255, 118, 86, 255}
                                  : SDL_Color{255, 196, 120, 245}, false);
            y += 10;
        };
        if (netPlayers.empty()) {
            scoreRow(playerName, dmFrags, true);
        } else {
            for (const NetPlayer& p : netPlayers)
                scoreRow(p.name, p.frags, p.local);
        }
    }

    // Короткая подсказка в начале — тонкая полоска без рамки.
    if (introTimer < 14.0f) {
        float a = introTimer < 11.0f ? 1.0f : clampf((14.0f - introTimer) / 3.0f, 0.0f, 1.0f);
        std::string hint = dmMode
            ? (touch.enabled
                   ? "СЛЕВА - ИДТИ   СПРАВА - ПРЫЖОК, ОГОНЬ И ОРУЖИЕ"
                   : "A/D ИДТИ  W/↑ ВВЕРХ  ↓ ВНИЗ  S ОРУЖИЕ  CTRL ОГОНЬ")
            : (touch.enabled
                   ? "СЛЕВА - ИДТИ И ЛАЗАТЬ   СПРАВА - ПРЫЖОК И ОГОНЬ"
                   : "A/D ИДТИ  W/↑ ПРИЦЕЛ ВВЕРХ  S/↓ ВНИЗ  CTRL ВЫСТРЕЛ");
        int tw = pixfont::textWidth(hint, 1);
        SDL_SetRenderDrawColor(ren, 8, 6, 10, static_cast<Uint8>(120 * a));
        SDL_Rect hp{VIEW_W / 2 - tw / 2 - 4, VIEW_H - 13, tw + 8, 10};
        SDL_RenderFillRect(ren, &hp);
        pixfont::drawText(ren, VIEW_W / 2 - tw / 2, VIEW_H - 11, hint, 1,
                          SDL_Color{220, 205, 180, static_cast<Uint8>(210 * a)},
                          false);
    }

    // Локальная смерть в DEATHMATCH: управление замирает до возрождения.
    if (dmMode && dmHp <= 0) {
        SDL_SetRenderDrawColor(ren, 46, 5, 10, 128);
        SDL_RenderFillRect(ren, nullptr);
        pixfont::drawTextCentered(ren, VIEW_W / 2, VIEW_H / 2 - 20,
                                  "ВЫ УБИТЫ", 3, SDL_Color{255, 90, 78, 255});
        pixfont::drawTextCentered(ren, VIEW_W / 2, VIEW_H / 2 + 6,
                                  "ВОЗРОЖДЕНИЕ...", 1,
                                  SDL_Color{255, 200, 170, 235}, false);
    }
}

void Game::drawTouchControls()
{
    if (!touch.enabled) return;
    touch.setVisibleForState(state, exitAction != EXIT_NONE);
    // Смена оружия нужна только в сетевом DEATHMATCH.
    if (!(netGame && mpMode == 1)) touch.hide(TB_WEAPON);

    auto button = [&](int b, const char* label, int labelScale) {
        if (!touch.visible(b)) return;
        const SDL_Rect& r = touch.rect[b];
        bool down = touch.held[b];
        bool flat = (b == TB_NAME || b == TB_CHAT ||
                     (b >= TB_AV0 && b <= TB_AV5));
        if (!flat || down) {
            SDL_SetRenderDrawColor(ren, 14, 10, 16, down ? 190 : 120);
            SDL_RenderFillRect(ren, &r);
        }
        SDL_SetRenderDrawColor(ren,
                               down ? 255 : 226,
                               down ? 216 : 202,
                               down ? 150 : 176,
                               down ? 245 : 170);
        SDL_RenderDrawRect(ren, &r);
        if (!flat) {
            SDL_Rect inner{r.x + 2, r.y + 2, r.w - 4, r.h - 4};
            SDL_RenderDrawRect(ren, &inner);
        }
        if (label && *label) {
            int th = 7 * labelScale;
            pixfont::drawTextCentered(ren, r.x + r.w / 2,
                                      r.y + (r.h - th) / 2, label, labelScale,
                                      down ? SDL_Color{255, 240, 190, 255}
                                           : SDL_Color{232, 220, 196, 235},
                                      false);
        }
    };

    // В меню выстрел превращается в кнопку подтверждения.
    bool inMenu = (exitAction != EXIT_NONE || state == ST_TITLE || state == ST_SETTINGS ||
                   state == ST_SLIDE || state == ST_WIN ||
                   state == ST_GAMEOVER);
    button(TB_UP, "↑", 2);
    button(TB_DOWN, "↓", 2);
    button(TB_LEFT, "←", 2);
    button(TB_RIGHT, "→", 2);
    button(TB_JUMP, "ПРЫЖОК", 1);
    button(TB_SHOOT, inMenu ? "ОК" : "ОГОНЬ", inMenu ? 2 : 1);
    button(TB_WEAPON, "ОРУЖИЕ", 1);
    button(TB_BACK, "МЕНЮ", 1);
    button(TB_RESTART, "ЗАНОВО", 1);
}

void Game::drawExitConfirmation()
{
    SDL_SetRenderDrawColor(ren, 8, 5, 10, 210);
    SDL_RenderFillRect(ren, nullptr);
    SDL_Rect panel{72, 64, 336, 128};
    SDL_SetRenderDrawColor(ren, 28, 21, 30, 255);
    SDL_RenderFillRect(ren, &panel);
    SDL_SetRenderDrawColor(ren, 214, 174, 92, 255);
    SDL_RenderDrawRect(ren, &panel);
    pixfont::drawTextCentered(ren, VIEW_W / 2, 80,
        exitAction == EXIT_GAME ? "ВЫЙТИ ИЗ ИГРЫ?" : "ВЫЙТИ С УРОВНЯ?",
        2, SDL_Color{255, 222, 130, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 104,
        exitAction == EXIT_GAME ? "ИГРА БУДЕТ ЗАКРЫТА" : "ПРОГРЕСС ИГРЫ БУДЕТ ПОТЕРЯН",
        1, SDL_Color{212, 196, 170, 255});
    const char* choices[] = {"НЕТ, ОСТАТЬСЯ", "ДА, ВЫЙТИ"};
    for (int i = 0; i < 2; ++i) {
        int y = 126 + i * 24;
        bool selected = (i == (exitAccepted ? 1 : 0));
        if (selected) {
            SDL_Rect highlight{100, y - 4, 280, 21};
            SDL_SetRenderDrawColor(ren, 70, 54, 28, 255);
            SDL_RenderFillRect(ren, &highlight);
        }
        pixfont::drawTextCentered(ren, VIEW_W / 2, y, choices[i], 2,
            selected ? SDL_Color{255, 232, 160, 255} : SDL_Color{196, 184, 162, 255});
    }
    pixfont::drawTextCentered(ren, VIEW_W / 2, 178,
        touch.enabled ? "↑/↓ - ВЫБОР   ОК - ПОДТВЕРДИТЬ" : "↑/↓ - ВЫБОР   ENTER - ОК   ESC - НАЗАД",
        1, SDL_Color{150, 140, 128, 255});
}

void Game::drawTitleScreen()
{
    SDL_SetRenderDrawColor(ren, 8, 5, 10, 150);
    SDL_RenderFillRect(ren, nullptr);

    // золотые линейки
    SDL_SetRenderDrawColor(ren, 214, 174, 92, 140);
    SDL_Rect l1{70, 44, VIEW_W - 140, 1};
    SDL_Rect l2{70, 128, VIEW_W - 140, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 52, "АПАРТАМЕНТЫ", 3,
                              SDL_Color{255, 222, 130, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 84, "«ДАЙМОНД»", 3,
                              SDL_Color{238, 206, 120, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 112, "ПРИКЛЮЧЕНИЕ КОЛЯНА", 1,
                              SDL_Color{212, 196, 170, 255});

    const char* items[4] = {"НОВАЯ ИГРА", "НАСТРОЙКИ",
                            "СЕТЕВАЯ ИГРА", "ВЫХОД"};
    for (int i = 0; i < 4; ++i) {
        int y = 146 + i * 22;
        bool sel = (i == menuIndex);
        if (sel) {
            SDL_SetRenderDrawColor(ren, 70, 54, 28, 210);
            SDL_Rect bg{VIEW_W / 2 - 98, y - 4, 196, 17};
            SDL_RenderFillRect(ren, &bg);
            SDL_SetRenderDrawColor(ren, 214, 174, 92, 220);
            SDL_Rect ln{VIEW_W / 2 - 98, y + 13, 196, 1};
            SDL_RenderFillRect(ren, &ln);
        }
        pixfont::drawTextCentered(ren, VIEW_W / 2, y, items[i], 2,
                                  sel ? SDL_Color{255, 232, 160, 255}
                                      : SDL_Color{196, 184, 162, 255});
    }

    pixfont::drawTextCentered(ren, VIEW_W / 2, 238,
                              touch.enabled ? "↑/↓ - ВЫБОР   ОК - ПОДТВЕРДИТЬ"
                                         : "W/S ИЛИ ↑/↓ - ВЫБОР   ENTER - ОК", 1,
                              SDL_Color{196, 176, 148, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 252,
                              touch.enabled ? "МЕНЮ - ВЫХОД ИЗ ИГРЫ"
                                            : "F11 - ПОЛНЫЙ ЭКРАН", 1,
                              SDL_Color{150, 140, 128, 255});
}

void Game::drawSettingsScreen()
{
    SDL_SetRenderDrawColor(ren, 8, 5, 10, 190);
    SDL_RenderFillRect(ren, nullptr);

    // золотые линейки
    SDL_SetRenderDrawColor(ren, 214, 174, 92, 140);
    SDL_Rect l1{40, 20, VIEW_W - 80, 1};
    SDL_Rect l2{40, 206, VIEW_W - 80, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 26, "НАСТРОЙКИ", 2,
                              SDL_Color{255, 222, 130, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 44, "УПРАВЛЕНИЕ", 1,
                              SDL_Color{196, 176, 148, 255});

    // Заголовки двух колонок с клавишами.
    pixfont::drawText(ren, 386 - pixfont::textWidth("КНОПКА 1", 1), 56,
                      "КНОПКА 1", 1, SDL_Color{170, 158, 138, 255});
    pixfont::drawText(ren, 452 - pixfont::textWidth("КНОПКА 2", 1), 56,
                      "КНОПКА 2", 1, SDL_Color{170, 158, 138, 255});

    const int rows = CA_COUNT + 1;
    const int slotRight[2] = {386, 452};
    for (int i = 0; i < rows; ++i) {
        int y = 72 + i * 17;
        bool sel = (i == settingsIndex);
        bool waiting = (i == bindTarget);
        if (sel) {
            if (waiting) SDL_SetRenderDrawColor(ren, 84, 44, 30, 215);
            else         SDL_SetRenderDrawColor(ren, 56, 44, 24, 215);
            SDL_Rect bg{44, y - 3, 412, 13};
            SDL_RenderFillRect(ren, &bg);
            if (waiting) SDL_SetRenderDrawColor(ren, 230, 120, 70, 230);
            else         SDL_SetRenderDrawColor(ren, 214, 174, 92, 230);
            SDL_Rect mark{44, y - 3, 2, 13};
            SDL_RenderFillRect(ren, &mark);
        }

        const char* label = (i < CA_COUNT) ? controlName(i) : "НАЗАД";
        SDL_Color lc = sel ? SDL_Color{246, 236, 214, 255}
                           : SDL_Color{190, 180, 160, 255};
        pixfont::drawText(ren, 56, y, label, 1, lc);

        if (i < CA_COUNT) {
            for (int s = 0; s < 2; ++s) {
                bool slotSel = sel && (s == settingsSlot);
                bool slotWaiting = waiting && (s == bindSlot);
                std::string key = slotWaiting ? "?"
                                              : keyLabel(controls.keys[i][s]);
                int tw = std::max(12, pixfont::textWidth(key, 1));
                if (slotSel) {
                    if (slotWaiting) SDL_SetRenderDrawColor(ren, 96, 46, 28, 235);
                    else             SDL_SetRenderDrawColor(ren, 96, 74, 38, 235);
                    SDL_Rect kr{slotRight[s] - tw - 4, y - 2, tw + 8, 11};
                    SDL_RenderFillRect(ren, &kr);
                }
                SDL_Color kc;
                if (slotWaiting)     kc = SDL_Color{255, 200, 130, 255};
                else if (slotSel)    kc = SDL_Color{255, 232, 160, 255};
                else if (controls.keys[i][s] == SDL_SCANCODE_UNKNOWN)
                                     kc = SDL_Color{120, 110, 100, 255};
                else                 kc = SDL_Color{212, 196, 170, 255};
                pixfont::drawText(ren, slotRight[s] - pixfont::textWidth(key, 1),
                                  y, key, 1, kc);
            }
        } else {
            const char* backKey = touch.enabled ? "МЕНЮ" : "ESC";
            pixfont::drawText(ren, 452 - pixfont::textWidth(backKey, 1), y,
                              backKey, 1, sel ? SDL_Color{255, 226, 150, 255}
                                              : SDL_Color{160, 150, 138, 255});
        }
    }

    if (bindTarget >= 0) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, 216,
                                  touch.enabled
                                      ? "НАЖМИТЕ КЛАВИШУ   МЕНЮ - ОТМЕНА"
                                      : "НАЖМИТЕ КЛАВИШУ   ESC - ОТМЕНА", 1,
                                  SDL_Color{235, 180, 120, 255});
    } else {
        pixfont::drawTextCentered(ren, VIEW_W / 2, 216,
                                  touch.enabled
                                      ? "↑/↓ - ВЫБОР   ←/→ - КНОПКА 1 / 2"
                                      : "W/S - ВЫБОР   A/D - КНОПКА 1 / 2", 1,
                                  SDL_Color{196, 176, 148, 255});
        pixfont::drawTextCentered(ren, VIEW_W / 2, 232,
                                  touch.enabled
                                      ? "ОК - СМЕНИТЬ   МЕНЮ - НАЗАД"
                                      : "ENTER - СМЕНИТЬ   ESC - НАЗАД", 1,
                                  SDL_Color{150, 140, 128, 255});
    }
}

void Game::drawMaskCutscene()
{
    // Полноэкранная сцена: Колян снимает маску с головы убитого пилота.
    // Маска уезжает вправо вместе с рукой, под ней открывается лицо
    // правой руки Лёхи — с цепью, шрамом и злой ухмылкой.
    const float t = clampf(maskTimer / MASK_TIME, 0.0f, 1.0f);
    const float grab = clampf(t * 2.2f, 0.0f, 1.0f);
    const float pull = clampf((t - 0.22f) / 0.78f, 0.0f, 1.0f);
    const float pe = pull * pull * (3.0f - 2.0f * pull);

    auto rect = [&](int x, int y, int w, int h, SDL_Color c) {
        SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
        SDL_Rect r{x, y, w, h};
        SDL_RenderFillRect(ren, &r);
    };

    // Ночной фон и холодный свет.
    SDL_SetRenderDrawColor(ren, 6, 5, 10, 255);
    SDL_RenderFillRect(ren, nullptr);
    for (int i = 0; i < 10; ++i) {
        Uint8 a = static_cast<Uint8>(16 + i * 3);
        rect(0, 20 + i * 20, VIEW_W, 20,
             SDL_Color{10, 12, 22, a});
    }
    rect(0, 196, VIEW_W, 76, SDL_Color{16, 14, 20, 255});
    rect(0, 194, VIEW_W, 2, SDL_Color{42, 36, 46, 255});
    fillCircle(242, 126, 92, SDL_Color{44, 36, 50, 46});
    fillCircle(242, 126, 64, SDL_Color{60, 48, 62, 54});

    // Тело в тёмной куртке лежит на крыше.
    rect(34, 176, 262, 74, SDL_Color{46, 28, 32, 255});
    rect(34, 176, 262, 8, SDL_Color{78, 42, 46, 255});
    rect(34, 204, 262, 2, SDL_Color{28, 18, 22, 255});

    const SDL_Color skin{214, 166, 130, 255};
    const SDL_Color skinShade{178, 128, 96, 255};
    const SDL_Color skinLight{236, 192, 154, 255};
    const SDL_Color hair{26, 22, 22, 255};
    const SDL_Color blood{112, 30, 34, 255};
    const SDL_Color chain{232, 198, 86, 255};

    // Шея и цепь на ней.
    rect(196, 158, 44, 30, skinShade);
    rect(202, 172, 38, 3, chain);
    rect(216, 175, 8, 5, chain);

    // Голова в профиль: затылок, череп, челюсть и нос.
    rect(190, 96, 88, 68, skin);
    rect(190, 96, 22, 52, hair);
    rect(190, 148, 52, 20, skinShade);
    rect(258, 118, 30, 34, skinLight);
    rect(272, 128, 10, 16, skinShade);
    rect(206, 132, 14, 18, skinShade);   // ухо
    // Закрытый глаз, бровь, шрам и ухмылка.
    rect(238, 124, 22, 3, SDL_Color{70, 42, 44, 255});
    rect(236, 118, 26, 3, hair);
    rect(248, 110, 2, 22, SDL_Color{168, 78, 68, 255});
    rect(250, 158, 20, 3, SDL_Color{118, 48, 48, 255});
    rect(252, 162, 16, 7, hair);
    rect(262, 160, 4, 2, SDL_Color{238, 214, 160, 255});
    // Засохшая кровь на виске.
    rect(224, 104, 10, 3, blood);
    rect(220, 108, 5, 6, blood);

    // Маска: светло-стальная пластина, которая закрывает лицо.
    const int mx = static_cast<int>(94.0f * pe);
    const int my = static_cast<int>(-30.0f * pe);
    const SDL_Color maskBase{142, 148, 142, 255};
    const SDL_Color maskDark{92, 98, 96, 255};
    const SDL_Color maskLight{186, 192, 184, 255};
    rect(212 + mx, 100 + my, 82, 66, maskDark);
    rect(216 + mx, 104 + my, 74, 58, maskBase);
    rect(220 + mx, 160 + my, 58, 12, maskBase);
    rect(216 + mx, 104 + my, 8, 54, maskLight);
    // Прорезь для глаза и решётка рта.
    rect(236 + mx, 126 + my, 28, 10, SDL_Color{16, 18, 20, 255});
    rect(240 + mx, 129 + my, 8, 4, SDL_Color{220, 70, 58, 190});
    rect(240 + mx, 156 + my, 34, 9, SDL_Color{34, 34, 38, 255});
    for (int i = 0; i < 5; ++i)
        rect(242 + mx + i * 7, 157 + my, 2, 7, SDL_Color{150, 154, 146, 255});
    // Заклёпки.
    rect(222 + mx, 112 + my, 4, 4, maskLight);
    rect(282 + mx, 112 + my, 4, 4, maskLight);
    rect(222 + mx, 150 + my, 4, 4, maskLight);
    rect(282 + mx, 150 + my, 4, 4, maskLight);
    // Лопнувший ремень у затылка.
    rect(188, 112, 24 - static_cast<int>(10 * pe), 8, SDL_Color{58, 44, 42, 255});

    // Рука в перчатке тянет маску вправо и вверх.
    const int handX = 296 + mx + static_cast<int>((1.0f - grab) * 150.0f);
    const int handY = 116 + my;
    rect(handX + 30, handY + 8, VIEW_W - handX - 22, 24,
         SDL_Color{34, 38, 54, 255});
    rect(handX + 30, handY + 8, VIEW_W - handX - 22, 4,
         SDL_Color{56, 62, 84, 255});
    rect(handX, handY, 38, 30, SDL_Color{44, 48, 62, 255});
    rect(handX + 2, handY + 2, 34, 6, SDL_Color{64, 68, 84, 255});
    // Пальцы, обхватившие край маски.
    rect(handX - 8, handY + 3, 14, 6, SDL_Color{52, 56, 72, 255});
    rect(handX - 10, handY + 11, 16, 6, SDL_Color{52, 56, 72, 255});
    rect(handX - 8, handY + 19, 14, 6, SDL_Color{46, 50, 66, 255});
    rect(handX + 34, handY + 10, 12, 4, SDL_Color{30, 34, 46, 255});

    // Искры и пыль от сорванной маски.
    for (int i = 0; i < 9; ++i) {
        int sx = 300 + mx - i * 13;
        int sy = 108 + my + (i * 17) % 40;
        Uint8 a = static_cast<Uint8>(40 + 120 * pe);
        rect(sx, sy, 2, 2, SDL_Color{210, 196, 160, a});
    }

    // Кинематографические полосы и лёгкие сканлайны.
    rect(0, 0, VIEW_W, 20, SDL_Color{0, 0, 0, 255});
    rect(0, VIEW_H - 20, VIEW_W, 20, SDL_Color{0, 0, 0, 255});
    for (int y = 22; y < VIEW_H - 22; y += 3)
        rect(0, y, VIEW_W, 1, SDL_Color{0, 0, 0, 18});

    if (t > 0.88f && std::fmod(titleBlink, 1.15f) < 0.78f) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, VIEW_H - 30,
                                  touch.enabled ? "ОК - ДАЛЬШЕ"
                                                : "ENTER - ДАЛЬШЕ", 1,
                                  SDL_Color{220, 200, 160, 255});
    }
}

void Game::drawCaseCutscene()
{
    // Полноэкранная сцена: чемодан Лёхи открывается, внутри — пачки долларов.
    const float t = clampf(caseTimer / CASE_TIME, 0.0f, 1.0f);
    const float open = clampf((t - 0.18f) / 0.42f, 0.0f, 1.0f);
    const float oe = open * open * (3.0f - 2.0f * open);
    const float reveal = clampf((t - 0.46f) / 0.32f, 0.0f, 1.0f);

    auto rect = [&](int x, int y, int w, int h, SDL_Color c) {
        SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
        SDL_Rect r{x, y, w, h};
        SDL_RenderFillRect(ren, &r);
    };

    // Ночной фон, тёплый свет и бетонный пол крыши.
    SDL_SetRenderDrawColor(ren, 5, 4, 8, 255);
    SDL_RenderFillRect(ren, nullptr);
    for (int i = 0; i < 10; ++i)
        rect(0, 16 + i * 20, VIEW_W, 20, SDL_Color{10, 10, 18, static_cast<Uint8>(14 + i * 3)});
    rect(0, 206, VIEW_W, 66, SDL_Color{18, 15, 16, 255});
    rect(0, 204, VIEW_W, 2, SDL_Color{44, 38, 36, 255});
    fillCircle(240, 168, 120, SDL_Color{64, 56, 30, 26});
    fillCircle(240, 168, 78, SDL_Color{96, 82, 42, 30});
    fillCircle(240, 186, 46, SDL_Color{130, 112, 54, 28});

    const int cx = 240;
    const int left = cx - 92, right = cx + 92;
    const int top = 158, bottom = 222;
    const int bw = right - left;

    const SDL_Color caseDark{72, 46, 28, 255};
    const SDL_Color caseMid{104, 68, 38, 255};
    const SDL_Color caseTrim{146, 100, 52, 255};
    const SDL_Color caseLight{178, 128, 66, 255};
    const SDL_Color brass{222, 184, 84, 255};
    const SDL_Color lining{88, 24, 30, 255};

    // Тень под чемоданом.
    rect(left + 8, bottom + 2, bw - 16, 6, SDL_Color{0, 0, 0, 90});

    // Крышка: закрытая накрывает корпус, затем откидывается назад.
    const int lidBaseY = top + 2;
    const int lidH = static_cast<int>(64.0f * (1.0f - oe * 0.82f));
    const int lidTop = lidBaseY - lidH;
    rect(left + 6, lidTop, bw - 12, lidH, caseDark);
    rect(left + 6, lidTop, bw - 12, 4, caseMid);
    if (oe > 0.12f) {
        const int inH = std::max(4, lidH - 10);
        rect(left + 12, lidTop + 6, bw - 24, inH, lining);
        rect(cx - 34, lidTop + 6, 6, inH, SDL_Color{158, 126, 72, 255});
        rect(cx + 28, lidTop + 6, 6, inH, SDL_Color{158, 126, 72, 255});
    }

    // Корпус чемодана.
    rect(left, top, bw, bottom - top, caseDark);
    rect(left, top, bw, 5, caseMid);
    rect(left, top, 7, bottom - top, caseTrim);
    rect(right - 7, top, 7, bottom - top, caseTrim);
    rect(left, bottom - 8, bw, 8, caseDark);
    rect(left, bottom - 8, bw, 3, caseTrim);
    // Уголки и заклёпки.
    rect(left + 1, top + 1, 4, 4, brass);
    rect(right - 5, top + 1, 4, 4, brass);
    rect(left + 1, bottom - 5, 4, 4, brass);
    rect(right - 5, bottom - 5, 4, 4, brass);

    // Внутренняя обивка и пачки долларов.
    rect(left + 8, top + 6, bw - 16, bottom - top - 14, lining);
    if (reveal > 0.0f) {
        const int stacks = 7;
        for (int i = 0; i < stacks; ++i) {
            float local = clampf((reveal - i * 0.05f) / 0.65f, 0.0f, 1.0f);
            int sh = 9 + (i * 5) % 7;
            int sx = left + 14 + i * 23;
            int baseY = 208 - (i % 3) * 2;
            int sy = baseY - sh - static_cast<int>((1.0f - local) * 16.0f);
            if (sx + 21 > right - 10) break;
            rect(sx, sy, 21, sh, SDL_Color{48, 122, 62, 255});
            rect(sx + 2, sy + 2, 17, 2, SDL_Color{104, 186, 108, 255});
            rect(sx, sy + sh / 2, 21, 2, SDL_Color{24, 70, 40, 255});
            rect(sx + 3, sy + sh / 2 + 3, 5, 1, SDL_Color{214, 240, 198, 220});
        }
        // Верхняя пачка с бумажной лентой.
        if (reveal > 0.55f) {
            int sy = 176 - static_cast<int>((1.0f - reveal) * 18.0f);
            rect(cx - 26, sy, 52, 13, SDL_Color{58, 140, 70, 255});
            rect(cx - 26, sy, 52, 3, SDL_Color{118, 202, 118, 255});
            rect(cx - 4, sy - 2, 8, 17, SDL_Color{224, 210, 168, 255});
            rect(cx - 2, sy, 4, 13, SDL_Color{168, 152, 112, 255});
        }
    }

    // Передняя стенка и замки.
    rect(left + 4, bottom - 10, bw - 8, 10, caseMid);
    rect(left + 4, bottom - 10, bw - 8, 3, caseLight);
    const int latchOff = static_cast<int>(oe * 12.0f);
    rect(cx - 34 - latchOff, top - 1, 12, 6, brass);
    rect(cx + 22 + latchOff, top - 1, 12, 6, brass);
    rect(cx - 30 - latchOff, top + 1, 4, 2, SDL_Color{255, 240, 170, 255});
    rect(cx + 26 + latchOff, top + 1, 4, 2, SDL_Color{255, 240, 170, 255});

    // Блики и искры от денег.
    if (reveal > 0.2f) {
        for (int i = 0; i < 14; ++i) {
            int sx = left + 20 + (i * 37) % (bw - 40);
            int sy = 164 + (i * 23) % 44;
            Uint8 a = static_cast<Uint8>(50 + 160 * reveal);
            rect(sx, sy, 2, 2, SDL_Color{220, 255, 190, a});
        }
    }

    // Кинематографические полосы и сканлайны.
    rect(0, 0, VIEW_W, 20, SDL_Color{0, 0, 0, 255});
    rect(0, VIEW_H - 20, VIEW_W, 20, SDL_Color{0, 0, 0, 255});
    for (int y = 22; y < VIEW_H - 22; y += 3)
        rect(0, y, VIEW_W, 1, SDL_Color{0, 0, 0, 18});

    if (t > 0.72f) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, 30, "ЧЕМОДАН ЛЁХИ", 1,
                                  SDL_Color{226, 204, 150, 255});
    }
    if (t > 0.88f && std::fmod(titleBlink, 1.15f) < 0.78f) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, VIEW_H - 30,
                                  touch.enabled ? "ОК - ДАЛЬШЕ"
                                                : "ENTER - ДАЛЬШЕ", 1,
                                  SDL_Color{220, 200, 160, 255});
    }
}

void Game::drawSlideScreen()
{
    SDL_SetRenderDrawColor(ren, 6, 4, 8, 238);
    SDL_RenderFillRect(ren, nullptr);

    SDL_SetRenderDrawColor(ren, 214, 174, 92, 150);
    SDL_Rect l1{54, 54, VIEW_W - 108, 1};
    SDL_Rect l2{54, 212, VIEW_W - 108, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 34,
                              slideInLevel ? "КРЫША ОСОБНЯКА"
                                           : "МЕЖДУ ЭТАЖАМИ", 1,
                              SDL_Color{196, 176, 148, 255});

    if (slideWallScene) {
        drawSlideWall();
    } else if (slideIndex >= 0 && slideIndex < static_cast<int>(slideTexts.size())) {
        std::vector<std::string> lines =
            pixfont::wrapText(slideTexts[slideIndex], 32);
        int lineH = 22;
        int top = (VIEW_H - static_cast<int>(lines.size()) * lineH) / 2 - 4;
        for (size_t i = 0; i < lines.size(); ++i) {
            pixfont::drawTextCentered(ren, VIEW_W / 2,
                                      top + static_cast<int>(i) * lineH,
                                      lines[i], 2,
                                      SDL_Color{246, 232, 198, 255});
        }
    }

    std::string counter = "СЛАЙД " + std::to_string(slideIndex + 1) + " / " +
                          std::to_string(static_cast<int>(slideTexts.size()));
    pixfont::drawTextCentered(ren, VIEW_W / 2, 222, counter, 1,
                              SDL_Color{150, 140, 128, 255});

    if (std::fmod(titleBlink, 1.15f) < 0.78f) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, 240,
                                  touch.enabled ? "ОК - ДАЛЬШЕ"
                                             : "ENTER - ДАЛЬШЕ", 1,
                                  SDL_Color{235, 210, 160, 255});
    }
}

void Game::drawSlideWall()
{
    // Кадр-«фотография»: бетонная стена у лифта, на которой Лёха оставил
    // надпись баллончиком. Рисуем её вместо текста слайда.
    const int px = 56;
    const int py = 58;
    const int pw = VIEW_W - 112;
    const int ph = 146;
    const int floorY = py + ph - 16;

    // Бетон: вертикальные полосы и мелкие пятна.
    for (int y = 0; y < ph; ++y) {
        uint32_t h = hash2(px, py + y);
        int v = 44 + static_cast<int>((h >> 4) % 9);
        SDL_SetRenderDrawColor(ren, static_cast<Uint8>(v),
                               static_cast<Uint8>(v + 1),
                               static_cast<Uint8>(v + 1), 255);
        SDL_Rect band{px, py + y, pw, 1};
        SDL_RenderFillRect(ren, &band);
    }
    for (int bx = 0; bx < pw; bx += 46) {
        SDL_SetRenderDrawColor(ren, 34, 35, 35, 255);
        SDL_Rect seam{px + bx, py, 1, floorY - py};
        SDL_RenderFillRect(ren, &seam);
        SDL_SetRenderDrawColor(ren, 62, 64, 64, 90);
        SDL_Rect seamHi{px + bx + 1, py, 1, floorY - py};
        SDL_RenderFillRect(ren, &seamHi);
        for (int by = py + 18; by < floorY; by += 34) {
            uint32_t h = hash2(px + bx, by);
            SDL_SetRenderDrawColor(ren, 30, 31, 31, 160);
            SDL_Rect blot{px + bx + 3 + static_cast<int>(h % 20),
                          by + static_cast<int>((h >> 5) % 12),
                          6 + static_cast<int>((h >> 9) % 18), 2};
            SDL_RenderFillRect(ren, &blot);
            SDL_SetRenderDrawColor(ren, 88, 90, 88, 110);
            SDL_Rect bolt{px + bx + 2, by, 2, 2};
            SDL_RenderFillRect(ren, &bolt);
        }
    }
    // Горизонтальные швы плит.
    for (int by = py + 36; by < floorY; by += 38) {
        SDL_SetRenderDrawColor(ren, 26, 27, 27, 255);
        SDL_Rect seam{px, by, pw, 1};
        SDL_RenderFillRect(ren, &seam);
        SDL_SetRenderDrawColor(ren, 70, 72, 70, 70);
        SDL_Rect seamLo{px, by + 1, pw, 1};
        SDL_RenderFillRect(ren, &seamLo);
    }

    // Кабельный лоток под потолком кадра и свисающая петля.
    SDL_SetRenderDrawColor(ren, 30, 31, 32, 255);
    SDL_Rect tray{px, py + 2, pw, 5};
    SDL_RenderFillRect(ren, &tray);
    SDL_SetRenderDrawColor(ren, 58, 60, 60, 255);
    SDL_Rect trayHi{px, py + 2, pw, 1};
    SDL_RenderFillRect(ren, &trayHi);
    SDL_SetRenderDrawColor(ren, 20, 20, 22, 255);
    for (int i = 0; i < 3; ++i) {
        SDL_Rect cable{px + 12 + i * 5, py + 7, 2, 8 + i * 3};
        SDL_RenderFillRect(ren, &cable);
    }
    SDL_SetRenderDrawColor(ren, 22, 22, 24, 255);
    SDL_RenderDrawLine(ren, px + 306, py + 7, px + 312, py + 16);
    SDL_RenderDrawLine(ren, px + 312, py + 16, px + 320, py + 8);
    SDL_RenderDrawLine(ren, px + 312, py + 16, px + 306, py + 30);

    // Аварийная лампа в углу: мигает, как на техническом этаже.
    const float blink = std::fmod(titleBlink, 2.7f);
    const bool lit = blink < 2.10f;
    if (lit) {
        fillTriangle(px + 22, py + 12, px + 4, floorY, px + 46, floorY,
                     SDL_Color{255, 196, 96, 16});
        fillTriangle(px + 22, py + 12, px + 10, floorY - 22, px + 38,
                     floorY - 22, SDL_Color{255, 214, 128, 12});
    }
    SDL_SetRenderDrawColor(ren, 26, 24, 22, 255);
    SDL_Rect lampArm{px + 16, py + 9, 12, 2};
    SDL_RenderFillRect(ren, &lampArm);
    SDL_SetRenderDrawColor(ren, lit ? 255 : 132, lit ? 214 : 118,
                           lit ? 132 : 74, 255);
    SDL_Rect bulb{px + 19, py + 11, 8, 4};
    SDL_RenderFillRect(ren, &bulb);
    SDL_SetRenderDrawColor(ren, 46, 38, 30, 200);
    SDL_Rect guard{px + 19, py + 9, 8, 1};
    SDL_RenderFillRect(ren, &guard);

    // Пол коридора с грязной лужицей.
    SDL_SetRenderDrawColor(ren, 30, 29, 31, 255);
    SDL_Rect floor{px, floorY, pw, ph - (floorY - py)};
    SDL_RenderFillRect(ren, &floor);
    SDL_SetRenderDrawColor(ren, 54, 52, 54, 255);
    SDL_Rect floorEdge{px, floorY, pw, 1};
    SDL_RenderFillRect(ren, &floorEdge);
    SDL_SetRenderDrawColor(ren, 22, 22, 24, 255);
    SDL_Rect puddle{px + 96, floorY + 5, 46, 4};
    SDL_RenderFillRect(ren, &puddle);

    // Сама надпись: два слоя, будто краска легла неровно.
    const SDL_Color paint{208, 204, 190, 255};
    const SDL_Color paintLo{98, 94, 88, 160};
    const SDL_Color red{168, 54, 50, 230};
    const std::string line1 = "ЛЁХА БЫЛ";
    const std::string line2 = "ЗДЕСЬ";
    int x1 = VIEW_W / 2 - pixfont::textWidth(line1, 3) / 2;
    int x2 = VIEW_W / 2 - pixfont::textWidth(line2, 3) / 2;
    int y1 = 96;
    int y2 = 128;

    // Тёмный подслой и светлая краска сверху; вокруг — редкие брызги.
    pixfont::drawText(ren, x1 + 1, y1 + 1, line1, 3, paintLo, false);
    pixfont::drawText(ren, x1 + 2, y2 + 1, line2, 3, paintLo, false);
    pixfont::drawText(ren, x1, y1, line1, 3, paint, false);
    pixfont::drawText(ren, x2, y2, line2, 3, paint, false);
    // В шрифте 5x7 у «Ё» нет диакритики: дорисовываем две точки над второй
    // буквой, чтобы на стене читалось именно «ЛЁХА».
    {
        int ex = x1 + 18;
        SDL_SetRenderDrawColor(ren, paintLo.r, paintLo.g, paintLo.b, 180);
        SDL_Rect s1{ex + 4, y1 - 4, 3, 2};
        SDL_Rect s2{ex + 10, y1 - 4, 3, 2};
        SDL_RenderFillRect(ren, &s1);
        SDL_RenderFillRect(ren, &s2);
        SDL_SetRenderDrawColor(ren, paint.r, paint.g, paint.b, 255);
        SDL_Rect d1{ex + 4, y1 - 5, 3, 2};
        SDL_Rect d2{ex + 10, y1 - 5, 3, 2};
        SDL_RenderFillRect(ren, &d1);
        SDL_RenderFillRect(ren, &d2);
    }
    SDL_SetRenderDrawColor(ren, paint.r, paint.g, paint.b, 170);
    for (int i = 0; i < 22; ++i) {
        uint32_t h = hash2(i * 13 + 5, 77);
        int sx2 = x1 - 12 + static_cast<int>(h % (pixfont::textWidth(line1, 3) + 24));
        int sy2 = y1 - 8 + static_cast<int>((h >> 8) % 62);
        SDL_Rect speck{sx2, sy2, 1 + static_cast<int>((h >> 16) % 2), 1};
        SDL_RenderFillRect(ren, &speck);
    }

    // Потёки краски под буквами.
    auto drip = [&](int x, int top, int len) {
        SDL_SetRenderDrawColor(ren, paint.r, paint.g, paint.b, 220);
        SDL_Rect stream{x, top, 1, len};
        SDL_RenderFillRect(ren, &stream);
        SDL_SetRenderDrawColor(ren, paint.r, paint.g, paint.b, 140);
        SDL_Rect drop{x - 1, top + len, 3, 1};
        SDL_RenderFillRect(ren, &drop);
    };
    drip(x1 + 18, y1 + 21, 6);
    drip(x1 + 62, y1 + 21, 9);
    drip(x1 + 104, y1 + 21, 4);
    drip(x2 + 12, y2 + 21, 8);
    drip(x2 + 54, y2 + 21, 11);

    // Красный росчерк и стрелка в сторону лифта.
    SDL_SetRenderDrawColor(ren, red.r, red.g, red.b, 210);
    SDL_Rect tagLine{x1 - 4, y2 + 30, pixfont::textWidth(line1, 3) + 14, 1};
    SDL_RenderFillRect(ren, &tagLine);
    SDL_RenderDrawLine(ren, px + 268, py + 108, px + 322, py + 108);
    SDL_RenderDrawLine(ren, px + 322, py + 108, px + 312, py + 103);
    SDL_RenderDrawLine(ren, px + 322, py + 108, px + 312, py + 113);
}

void Game::drawLevelSelectScreen()
{
    // DEV: экран выбора уровня за секретной дверью.
    SDL_SetRenderDrawColor(ren, 6, 4, 8, 238);
    SDL_RenderFillRect(ren, nullptr);

    SDL_SetRenderDrawColor(ren, 90, 220, 240, 160);
    SDL_Rect l1{54, 54, VIEW_W - 108, 1};
    SDL_Rect l2{54, 184, VIEW_W - 108, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 28, "DEV: ВЫБОР УРОВНЯ", 2,
                              SDL_Color{140, 236, 250, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 48,
                              "СЕКРЕТНАЯ ДВЕРЬ — ТОЛЬКО ДЛЯ РАЗРАБОТКИ", 1,
                              SDL_Color{150, 140, 128, 255});

    static const char* const levelNames[LEVEL_COUNT] = {
        "ОСОБНЯК", "ТЕХЭТАЖ", "ВЕСТИБЮЛЬ", "ПАРКОВКА", "ЛЕСОПИЛКА",
        "ВОКЗАЛ", "ЗАБРОШЕННЫЙ ОСОБНЯК", "КРЫША ОСОБНЯКА"
    };
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        bool sel = (i == levelSelectIndex);
        int y = 60 + i * 15;

        if (sel) {
            SDL_SetRenderDrawColor(ren, 30, 74, 88, 220);
            SDL_Rect hl{VIEW_W / 2 - 150, y - 4, 300, 15};
            SDL_RenderFillRect(ren, &hl);
            SDL_SetRenderDrawColor(ren, 100, 224, 240, 255);
            SDL_Rect hlTop{VIEW_W / 2 - 150, y - 4, 300, 1};
            SDL_Rect hlBot{VIEW_W / 2 - 150, y + 10, 300, 1};
            SDL_RenderFillRect(ren, &hlTop);
            SDL_RenderFillRect(ren, &hlBot);
        }

        std::string label = "УРОВЕНЬ " + std::to_string(i + 1) + " — " +
                            ((i >= 0 && i < LEVEL_COUNT) ? levelNames[i] : "");
        pixfont::drawTextCentered(ren, VIEW_W / 2, y,
                                  label, sel ? 2 : 1,
                                  sel ? SDL_Color{255, 236, 170, 255}
                                      : SDL_Color{176, 166, 150, 255});
    }

    pixfont::drawTextCentered(ren, VIEW_W / 2, 194,
                              "W/S ИЛИ ↑/↓ - ВЫБОР", 1,
                              SDL_Color{196, 176, 148, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 222,
                              "ENTER - ЗАГРУЗИТЬ   ESC - НАЗАД В ИГРУ", 1,
                              SDL_Color{150, 140, 128, 255});

    pixfont::drawText(ren, 8, 8, "DEV", 1, SDL_Color{90, 220, 240, 255});
}

void Game::drawWinScreen()
{
    if (mpMode == 1 && dmWinnerId != 0) {
        // Итоги сетевого DEATHMATCH.
        SDL_SetRenderDrawColor(ren, 8, 10, 26, 160);
        SDL_RenderFillRect(ren, nullptr);
        drawParticles();

        SDL_SetRenderDrawColor(ren, 220, 184, 96, 160);
        SDL_Rect l1{64, 52, VIEW_W - 128, 1};
        SDL_Rect l2{64, 188, VIEW_W - 128, 1};
        SDL_RenderFillRect(ren, &l1);
        SDL_RenderFillRect(ren, &l2);

        NetPlayer* winner = mpPlayerById(dmWinnerId);
        std::string wname = winner ? winner->name : "ИГРОК";
        pixfont::drawTextCentered(ren, VIEW_W / 2, 66, "DEATHMATCH", 3,
                                  SDL_Color{255, 226, 140, 255});
        pixfont::drawTextCentered(ren, VIEW_W / 2, 100,
                                  "ПОБЕДИЛ " + wname, 2,
                                  SDL_Color{255, 170, 120, 255});

        int y = 122;
        if (netPlayers.empty()) {
            SDL_SetRenderDrawColor(ren, 60, 30, 28, 200);
            SDL_Rect hl{140, y - 2, 200, 11};
            SDL_RenderFillRect(ren, &hl);
            pixfont::drawText(ren, 148, y, playerName, 1,
                              SDL_Color{255, 232, 160, 255}, false);
            std::string fr = std::to_string(dmFrags);
            pixfont::drawText(ren, 316 - pixfont::textWidth(fr, 1), y, fr, 1,
                              SDL_Color{255, 196, 120, 255}, false);
        } else {
            for (const NetPlayer& p : netPlayers) {
                bool local = p.local;
                if (local) {
                    SDL_SetRenderDrawColor(ren, 60, 30, 28, 200);
                    SDL_Rect hl{140, y - 2, 200, 11};
                    SDL_RenderFillRect(ren, &hl);
                }
                pixfont::drawText(ren, 148, y, pixfont::utf8Prefix(p.name, 12), 1,
                                  local ? SDL_Color{255, 232, 160, 255}
                                        : SDL_Color{220, 208, 190, 240},
                                  false);
                std::string fr = std::to_string(p.frags);
                pixfont::drawText(ren, 316 - pixfont::textWidth(fr, 1), y, fr,
                                  1, SDL_Color{255, 196, 120, 245}, false);
                y += 14;
            }
        }

        if (std::fmod(titleBlink, 1.15f) < 0.78f) {
            pixfont::drawTextCentered(ren, VIEW_W / 2, VIEW_H - 34,
                                      touch.enabled ? "ЗАНОВО - В МЕНЮ"
                                                    : "R - ВЕРНУТЬСЯ В МЕНЮ",
                                      2, SDL_Color{255, 232, 170, 255});
        }
        return;
    }

    SDL_SetRenderDrawColor(ren, 8, 10, 26, 150);
    SDL_RenderFillRect(ren, nullptr);
    drawParticles();

    SDL_SetRenderDrawColor(ren, 220, 184, 96, 160);
    SDL_Rect l1{64, 64, VIEW_W - 128, 1};
    SDL_Rect l2{64, 168, VIEW_W - 128, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    const bool bossWin = (levelIndex == 3);
    const bool sawmillWin = (levelIndex == 4);
    const bool stationWin = (levelIndex == 5);
    const bool mansionWin = (levelIndex == 6);
    const bool roofWin = (levelIndex == 7);
    pixfont::drawTextCentered(ren, VIEW_W / 2, 80,
                              roofWin     ? "ЛЁХА ОТВЕТИЛ ЗА ВСЁ!"
                              : mansionWin ? "ОСОБНЯК ПРОЙДЕН!"
                              : stationWin ? "ВОКЗАЛ ПРОЙДЕН!"
                              : sawmillWin ? "ЛЕСОПИЛКА ПРОЙДЕНА!"
                              : bossWin    ? "БОСС ПОВЕРЖЕН!"
                                           : "КОЛЯН ВЫБРАЛСЯ!", 3,
                              SDL_Color{255, 226, 140, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 124,
                              roofWin     ? "КРЫША ЗАБРОШЕННОГО ОСОБНЯКА"
                              : mansionWin ? "ЗАБРОШЕННЫЙ ОСОБНЯК"
                              : stationWin ? "ЗАБРОШЕННЫЙ ВОКЗАЛ"
                              : sawmillWin ? "ЗАБРОШЕННАЯ ЛЕСОПИЛКА"
                              : bossWin  ? "КОЛЯН УЕХАЛ НА ДЖИПЕ"
                                         : "ИЗ АПАРТАМЕНТОВ «ДАЙМОНД»", 2,
                              SDL_Color{230, 220, 200, 255});

    if (std::fmod(titleBlink, 1.15f) < 0.78f) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, 192,
                                  touch.enabled ? "ЗАНОВО - НОВАЯ ИГРА"
                                             : "R - ИГРАТЬ СНОВА", 2,
                                  SDL_Color{255, 232, 170, 255});
    }
    std::string stats = (bossWin || roofWin)
        ? "ОЧКИ: " + std::to_string(score) +
              "   МОНСТРОВ: " + std::to_string(kills)
        : "КУБКИ 3/3   ОЧКИ: " + std::to_string(score) +
              "   МОНСТРОВ: " + std::to_string(kills);
    pixfont::drawTextCentered(ren, VIEW_W / 2, 226, stats, 1,
                              SDL_Color{190, 180, 160, 255});
}

void Game::drawDeathOverlay()
{
    const bool spider = (deathCause == DEATH_SPIDER);
    const bool bullet = (deathCause == DEATH_BULLET);
    const bool dog = (deathCause == DEATH_DOBERMAN);
    const bool fall = (deathCause == DEATH_FALL);
    const bool suitcase = (deathCause == DEATH_SUITCASE);
    const bool boss = (deathCause == DEATH_BOSS);
    const bool blast = boss || (deathCause == DEATH_GRENADE);
    float t = deathTimer;

    SDL_SetRenderDrawColor(ren, 6, 3, 8, 170);
    SDL_RenderFillRect(ren, nullptr);

    // маленькое окно по центру — без единой надписи, всего на несколько
    // пикселей больше самого Коляна в кадре
    SDL_Rect panel{VIEW_W / 2 - 50, (VIEW_H - 100) / 2, 100, 100};
    SDL_SetRenderDrawColor(ren, 20, 14, 20, 242);
    SDL_RenderFillRect(ren, &panel);

    SDL_Color edge = spider ? SDL_Color{178, 86, 140, 255}
                            : bullet ? SDL_Color{236, 196, 96, 255}
                            : dog ? SDL_Color{196, 52, 52, 255}
                            : boss ? SDL_Color{152, 42, 56, 255}
                            : (deathCause == DEATH_GRENADE)
                                  ? SDL_Color{214, 132, 58, 255}
                            : fall ? SDL_Color{132, 118, 104, 255}
                            : suitcase ? SDL_Color{176, 136, 78, 255}
                                  : SDL_Color{168, 112, 62, 255};
    SDL_SetRenderDrawColor(ren, edge.r, edge.g, edge.b, 255);
    SDL_RenderDrawRect(ren, &panel);
    SDL_SetRenderDrawColor(ren, static_cast<Uint8>(edge.r / 2),
                           static_cast<Uint8>(edge.g / 2),
                           static_cast<Uint8>(edge.b / 2), 255);
    SDL_Rect inner{panel.x + 3, panel.y + 3, panel.w - 6, panel.h - 6};
    SDL_RenderDrawRect(ren, &inner);

    SDL_RenderSetClipRect(ren, &panel);

    auto box = [&](int bx, int by, int bw, int bh, SDL_Color c) {
        SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
        SDL_Rect r{bx, by, bw, bh};
        SDL_RenderFillRect(ren, &r);
    };
    auto limb = [&](int x0, int y0, int x1, int y1, int th, SDL_Color c) {
        int dx = x1 - x0, dy = y1 - y0;
        int steps = std::max(1, std::max(std::abs(dx), std::abs(dy)) / 2);
        for (int i = 0; i <= steps; ++i) {
            int lx = x0 + dx * i / steps;
            int ly = y0 + dy * i / steps;
            box(lx - th / 2, ly - th / 2, th, th, c);
        }
    };

    if (spider) {
        // Смерть от паука: он спускается на нити и кусает.
        int px = panel.x + 24;
        int py = panel.y + 20;
        float k = clampf((t - 0.20f) / 1.05f, 0.0f, 1.0f);
        float bite = clampf((t - 0.80f) / 0.55f, 0.0f, 1.0f);
        SDL_Color badSkin{158, 86, 198, 255};
        SDL_Color skin{
            static_cast<Uint8>(238 + (badSkin.r - 238) * bite),
            static_cast<Uint8>(190 + (badSkin.g - 190) * bite),
            static_cast<Uint8>(150 + (badSkin.b - 150) * bite), 255};

        box(px + 1, py + 38, 46, 16, SDL_Color{52, 84, 148, 255});
        box(px + 1, py + 38, 46, 3, SDL_Color{190, 58, 62, 255});
        box(px + 7, py + 8, 32, 32, skin);
        box(px + 10, py + 40, 26, 3, skin);
        box(px + 5, py + 2, 36, 10, SDL_Color{62, 40, 30, 255});
        box(px + 4, py + 8, 4, 12, SDL_Color{62, 40, 30, 255});
        box(px + 38, py + 8, 4, 12, SDL_Color{62, 40, 30, 255});

        if (bite < 0.55f) {
            box(px + 13, py + 20, 8, 6, SDL_Color{248, 246, 240, 255});
            box(px + 26, py + 20, 8, 6, SDL_Color{248, 246, 240, 255});
            int look = (bite > 0.25f) ? 2 : 0;
            box(px + 15 + look, py + 22, 3, 3, SDL_Color{30, 22, 24, 255});
            box(px + 28 + look, py + 22, 3, 3, SDL_Color{30, 22, 24, 255});
        } else {
            SDL_SetRenderDrawColor(ren, 56, 16, 24, 255);
            for (int e = 0; e < 2; ++e) {
                int ex = px + (e == 0 ? 13 : 26);
                int ey = py + 20;
                SDL_RenderDrawLine(ren, ex, ey, ex + 7, ey + 6);
                SDL_RenderDrawLine(ren, ex + 7, ey, ex, ey + 6);
            }
        }
        if (bite > 0.35f && bite < 0.95f) {
            box(px + 19, py + 32, 9, 6, SDL_Color{90, 20, 28, 255});
            box(px + 22, py + 32, 3, 2, SDL_Color{240, 236, 226, 255});
        } else {
            box(px + 20, py + 33, 8, 2, SDL_Color{150, 72, 72, 255});
        }

        int jitter = (bite > 0.0f && bite < 1.0f)
                         ? static_cast<int>(std::sin(t * 42.0f) * 2.0f) : 0;
        int mx = px + 39 + jitter;
        int my = static_cast<int>(panel.y + 8 + k * (py + 22 - (panel.y + 8)));
        SDL_SetRenderDrawColor(ren, 210, 210, 220, 120);
        SDL_RenderDrawLine(ren, mx, panel.y + 4, mx, my - 4);
        SDL_SetRenderDrawColor(ren, 38, 24, 34, 255);
        for (int side = -1; side <= 1; side += 2) {
            for (int i = 0; i < 4; ++i) {
                int lx = mx + side * (6 + i);
                int ly = my + 1 - i * 2;
                SDL_RenderDrawLine(ren, mx, my, lx, ly - 2);
                SDL_RenderDrawLine(ren, lx, ly - 2, lx + side * 3, ly + 3);
            }
        }
        fillCircle(mx, my, 5, SDL_Color{82, 44, 62, 255});
        fillCircle(mx, my - 2, 3, SDL_Color{112, 64, 86, 255});
        box(mx - 2, my - 4, 2, 2, SDL_Color{255, 70, 60, 255});
        box(mx + 1, my - 4, 2, 2, SDL_Color{255, 70, 60, 255});
        box(mx - 2, my + 5, 5, 2, SDL_Color{30, 18, 26, 255});
    } else if (bullet) {
        // Смерть от пули: она входит в глаз, голова — строго в профиль.
        float u = clampf((t - 0.12f) / 0.60f, 0.0f, 1.0f);
        float impact = clampf((t - 0.72f) / 0.12f, 0.0f, 1.0f);
        float jt = clampf((t - 0.72f) / 0.32f, 0.0f, 1.0f);
        float jolt = -std::sin(jt * 3.14159265f) * 5.0f;

        int px = panel.x + 24 + static_cast<int>(jolt);
        int py = panel.y + 14;

        const SDL_Color skin{236, 188, 148, 255};
        const SDL_Color skinShade{204, 154, 120, 255};
        const SDL_Color hair{58, 38, 28, 255};

        // плечи, шарф, шея
        box(px - 14, py + 56, 82, 20, SDL_Color{52, 84, 148, 255});
        box(px - 14, py + 56, 82, 4, SDL_Color{190, 58, 62, 255});
        box(px + 18, py + 52, 32, 6, SDL_Color{190, 58, 62, 255});
        box(px + 26, py + 44, 20, 12, skinShade);

        // голова в профиль, лицом влево
        box(px + 2, py, 50, 48, skin);
        box(px + 44, py + 8, 10, 38, skinShade);
        // нос и подбородок
        fillTriangle(px + 2, py + 20, px - 6, py + 28, px + 2, py + 34, skinShade);
        box(px + 4, py + 44, 24, 6, skinShade);
        // волосы: затылок, макушка, чёлка
        box(px - 1, py - 5, 54, 12, hair);
        box(px + 40, py + 2, 15, 40, hair);
        box(px + 34, py + 8, 7, 13, hair);
        box(px + 3, py + 5, 12, 4, hair);
        // ухо поверх волос — сразу читается профиль
        box(px + 38, py + 23, 11, 13, skinShade);
        box(px + 41, py + 26, 4, 7, hair);

        // один глаз в профиль: пуля войдёт прямо в него
        int eyeY = py + 17;
        if (impact < 0.5f) {
            box(px + 11, eyeY, 13, 8, SDL_Color{248, 246, 240, 255});
            box(px + 14, eyeY + 2, 4, 4, SDL_Color{30, 22, 24, 255});
            box(px + 10, eyeY - 4, 17, 3, hair);
        } else {
            SDL_SetRenderDrawColor(ren, 56, 16, 24, 255);
            SDL_RenderDrawLine(ren, px + 11, eyeY + 4, px + 23, eyeY + 4);
            SDL_RenderDrawLine(ren, px + 11, eyeY + 2, px + 23, eyeY + 6);
            SDL_RenderDrawLine(ren, px + 11, eyeY + 6, px + 23, eyeY + 2);
        }
        // рот
        box(px + 5, py + 40, 12, 2, SDL_Color{150, 72, 72, 255});

        // цель пули — глаз
        float targetX = static_cast<float>(px + 23);
        float targetY = static_cast<float>(eyeY + 4);
        float startX = static_cast<float>(panel.x - 20);
        float tipX = startX + (targetX - startX) * u;

        // след полёта
        if (u > 0.05f && u < 1.0f) {
            SDL_SetRenderDrawColor(ren, 255, 214, 130, 95);
            SDL_RenderDrawLine(ren, static_cast<int>(tipX) - 34,
                               static_cast<int>(targetY),
                               static_cast<int>(tipX) - 8,
                               static_cast<int>(targetY));
            SDL_SetRenderDrawColor(ren, 255, 240, 190, 140);
            SDL_RenderDrawLine(ren, static_cast<int>(tipX) - 24,
                               static_cast<int>(targetY) - 1,
                               static_cast<int>(tipX) - 9,
                               static_cast<int>(targetY) - 1);
        }

        // крупная пуля: медный корпус, острая головка и яркий сердечник
        int hy = static_cast<int>(targetY);
        int tip = static_cast<int>(tipX);
        int tail = tip - 15;
        box(tail, hy - 3, 10, 6, SDL_Color{188, 138, 54, 255});
        box(tail, hy - 3, 2, 6, SDL_Color{120, 84, 34, 255});
        fillTriangle(tip - 5, hy - 4, tip - 5, hy + 4, tip, hy,
                     SDL_Color{236, 194, 92, 255});
        fillTriangle(tip - 5, hy - 4, tip - 5, hy, tip, hy,
                     SDL_Color{252, 226, 150, 255});
        box(tip - 12, hy - 2, 4, 2, SDL_Color{255, 250, 214, 235});

        // удар: кровь из глаза
        if (impact > 0.0f) {
            int cx = px + 18;
            int cy = eyeY + 4;
            box(cx - 3, cy - 2, 7, 5, SDL_Color{150, 30, 40, 235});
            box(cx - 1, cy + 3, 2, 7, SDL_Color{128, 24, 34, 210});
            box(cx + 3, cy + 5, 1, 5, SDL_Color{120, 22, 32, 190});
            float ia = clampf(1.0f - (t - 0.80f) / 0.5f, 0.0f, 1.0f);
            SDL_SetRenderDrawColor(ren, 200, 40, 50,
                                   static_cast<Uint8>(210 * ia));
            for (int i = 0; i < 7; ++i) {
                float a = 0.45f + i * 0.38f;
                int len = 6 + static_cast<int>(9.0f * impact);
                SDL_RenderDrawLine(ren, cx, cy,
                                   cx + static_cast<int>(std::cos(a) * len),
                                   cy - static_cast<int>(std::sin(a) * len) + 2);
            }

            // красные брызги из затылка: пуля вышла с другой стороны
            int bx = px + 52;
            int by = py + 16;
            float fade = clampf(1.0f - (t - 0.86f) / 0.95f, 0.0f, 1.0f);
            for (int i = 0; i < 9; ++i) {
                float a = -0.55f + i * 0.15f;
                int len = 8 + static_cast<int>(16.0f * impact) +
                          static_cast<int>(3.0f * std::sin(t * 31.0f + i));
                SDL_SetRenderDrawColor(ren, 206, 32, 44,
                                       static_cast<Uint8>(225 * fade));
                SDL_RenderDrawLine(ren, bx, by,
                                   bx + static_cast<int>(std::cos(a) * len),
                                   by + static_cast<int>(std::sin(a) * len));
            }
            for (int i = 0; i < 6; ++i) {
                int dx = 4 + static_cast<int>(std::fmod(t * 58.0f + i * 11.0f, 28.0f));
                int dy = -8 + ((i * 9) % 22);
                SDL_SetRenderDrawColor(ren, 176, 26, 36,
                                       static_cast<Uint8>(215 * fade));
                SDL_Rect drop{bx + dx, by + dy, 2, 2};
                SDL_RenderFillRect(ren, &drop);
            }
        }

        // рука Коляна дёрнулась к лицу
        limb(px + 10, py + 62, px + 5, py + 42, 6, skinShade);
        box(px + 1, py + 37, 8, 6, skin);
    } else if (fall) {
        // Падение: Колян летит вниз плашмя и распластывается на полу, а под
        // ним расползается красное пятно.
        const float landT = 0.62f;
        const float u = clampf(t / landT, 0.0f, 1.0f);
        const float fallEase = u * u;
        const float hit = clampf((t - landT) / 0.16f, 0.0f, 1.0f);
        const float pool = clampf((t - landT + 0.04f) / 1.15f, 0.0f, 1.0f);
        const int floorY = panel.y + 88;

        // Тёмная шахта и каменный пол внизу.
        SDL_SetRenderDrawColor(ren, 112, 98, 86, 120);
        for (int i = 0; i < 4; ++i) {
            int lx = panel.x + 18 + i * 18;
            SDL_RenderDrawLine(ren, lx, panel.y + 4, lx, panel.y + 46);
        }
        box(panel.x + 4, floorY, 92, 3, SDL_Color{72, 60, 52, 255});
        box(panel.x + 10, floorY + 3, 80, 2, SDL_Color{38, 30, 28, 255});

        // Красное пятно: от точки удара расползается неровная лужа.
        if (t >= landT - 0.03f) {
            const int pcx = panel.x + 50;
            const int pcy = floorY + 1;
            const int pw = 10 + static_cast<int>(pool * 58.0f);
            const int ph = 3 + static_cast<int>(pool * 7.0f);
            fillCircle(pcx, pcy, 3 + static_cast<int>(pool * 9.0f),
                       SDL_Color{92, 14, 22, 255});
            box(pcx - pw / 2, pcy - ph / 2, pw, ph,
                SDL_Color{118, 18, 28, 255});
            box(pcx - pw / 3, pcy - ph / 2 - 1, pw * 2 / 3, ph + 1,
                SDL_Color{146, 28, 36, 240});
            for (int i = 0; i < 7; ++i) {
                int dx = ((i * 19) % (pw + 10)) - (pw + 10) / 2;
                int dy = ((i * 7) % 5) - 2;
                box(pcx + dx, pcy + dy, 3 + (i % 2), 2,
                    SDL_Color{104, 16, 24, 215});
            }
            // Брызги разлетаются в стороны в момент удара.
            if (hit > 0.0f && hit < 1.0f) {
                float k = 1.0f - hit;
                for (int i = 0; i < 8; ++i) {
                    int side = (i % 2) ? 1 : -1;
                    int dx = side * (10 + i * 4);
                    int dy = -3 - (i % 3) * 2;
                    box(pcx + static_cast<int>(dx * hit), floorY + dy,
                        2, 2, SDL_Color{158, 40, 48,
                                        static_cast<Uint8>(210 * k)});
                }
            }
        }

        // Тело падает горизонтально, слегка выравниваясь в полёте.
        int tilt = static_cast<int>((1.0f - u) * 8.0f);
        int bodyY = panel.y - 22 +
                    static_cast<int>((floorY - 17 - (panel.y - 22)) * fallEase);
        int bounce = 0;
        if (t >= landT) {
            float b = clampf((t - landT) / 0.55f, 0.0f, 1.0f);
            bounce = -static_cast<int>(std::sin(b * 3.14159265f) * 4.0f *
                                       (1.0f - b));
        }
        const int bx = panel.x + 12;
        const int by = bodyY + bounce;

        const SDL_Color shirt{52, 84, 148, 255};
        const SDL_Color shirtShade{40, 62, 112, 255};
        const SDL_Color pants{40, 52, 74, 255};
        const SDL_Color shoe{28, 22, 22, 255};
        const SDL_Color skin{238, 190, 150, 255};
        const SDL_Color skinShade{206, 156, 122, 255};
        const SDL_Color hair{62, 40, 30, 255};

        // Ноги вытянуты влево, носки упираются в пол.
        box(bx + 4, by + 2 - tilt, 20, 6, pants);
        box(bx + 4, by + 9 - tilt, 20, 6, pants);
        box(bx, by + 3 - tilt, 6, 5, shoe);
        box(bx, by + 10 - tilt, 6, 5, shoe);

        // Туловище плашмя: синяя куртка, тёмный бок и красный шарф у шеи.
        box(bx + 22, by, 40, 15, shirt);
        box(bx + 22, by + 11, 40, 4, shirtShade);
        box(bx + 52, by, 10, 5, SDL_Color{190, 58, 62, 255});
        box(bx + 56, by + 4, 6, 3, SDL_Color{160, 44, 50, 255});

        // Руки раскинуты: одна выше туловища, другая упирается в пол.
        box(bx + 44, by - 6, 14, 5, shirt);
        box(bx + 56, by - 7, 6, 6, skin);
        box(bx + 40, by + 14, 16, 5, shirt);
        box(bx + 52, by + 14, 6, 5, skinShade);

        // Голова справа, лицом вниз: сверху волосы, снизу видна щека.
        const int headX = bx + 60;
        const int headY = by - 4 + tilt / 2;
        box(headX, headY, 18, 13, hair);
        box(headX + 2, headY + 10, 14, 4, skin);
        box(headX + 14, headY + 11, 4, 3, skinShade);
        box(headX, headY, 4, 8, hair);

        // Кровь на затылке и под головой.
        if (hit > 0.0f) {
            box(headX + 4, headY + 12, 12, 4, SDL_Color{128, 22, 32, 230});
            box(headX + 10, headY + 15, 5, 4, SDL_Color{110, 16, 26, 220});
        }
    } else if (suitcase) {
        // С потолка падает забытый чемодан и накрывает Коляна вместо головы.
        int px = panel.x + 20;
        int floorY = panel.y + 90;
        float hitT = 0.58f;
        float drop = clampf(t / hitT, 0.0f, 1.0f);
        bool hit = (t >= hitT);
        float bloodT = clampf((t - hitT) / 0.65f, 0.0f, 1.0f);

        auto mixc = [](SDL_Color a, SDL_Color b, float k) {
            k = clampf(k, 0.0f, 1.0f);
            return SDL_Color{
                static_cast<Uint8>(a.r + (b.r - a.r) * k),
                static_cast<Uint8>(a.g + (b.g - a.g) * k),
                static_cast<Uint8>(a.b + (b.b - a.b) * k),
                static_cast<Uint8>(a.a + (b.a - a.a) * k)};
        };

        box(panel.x + 6, floorY, 88, 3, SDL_Color{52, 44, 36, 255});
        box(panel.x + 12, floorY + 3, 76, 2, SDL_Color{30, 25, 22, 255});

        // ноги и ботинки
        box(px + 12, floorY - 22, 10, 22, SDL_Color{40, 52, 74, 255});
        box(px + 30, floorY - 22, 10, 22, SDL_Color{40, 52, 74, 255});
        box(px + 8, floorY - 4, 16, 4, SDL_Color{30, 24, 24, 255});
        box(px + 28, floorY - 4, 16, 4, SDL_Color{30, 24, 24, 255});

        // куртка: синяя, после удара постепенно краснеет от крови
        SDL_Color jacket = mixc(SDL_Color{52, 84, 148, 255},
                                SDL_Color{142, 30, 40, 255}, bloodT);
        SDL_Color trim = mixc(SDL_Color{190, 58, 62, 255},
                              SDL_Color{110, 18, 26, 255}, bloodT);
        box(px + 8, floorY - 48, 36, 27, jacket);
        box(px + 8, floorY - 48, 36, 4, trim);

        // До удара видна голова; после чемодан встаёт на её место.
        if (!hit) {
            box(px + 12, floorY - 74, 28, 26, SDL_Color{238, 190, 150, 255});
            box(px + 10, floorY - 78, 32, 9, SDL_Color{62, 40, 30, 255});
            box(px + 10, floorY - 58, 32, 3, SDL_Color{62, 40, 30, 255});
            box(px + 17, floorY - 64, 5, 5, SDL_Color{248, 246, 240, 255});
            box(px + 29, floorY - 64, 5, 5, SDL_Color{248, 246, 240, 255});
        }

        // чемодан: летит сверху и после удара занимает место головы
        int cw = 34, ch = 24;
        int startY = panel.y - ch - 2;
        int restY = floorY - 74;
        int cy = startY + static_cast<int>((restY - startY) * drop);
        if (hit) {
            int bounce = static_cast<int>(std::sin((t - hitT) * 24.0f) * 2.0f *
                                          (1.0f - bloodT));
            cy = restY + bounce;
        }
        int cx = px + 9;
        box(cx, cy, cw, ch, SDL_Color{96, 66, 40, 255});
        box(cx, cy, cw, 5, SDL_Color{132, 94, 56, 255});
        box(cx + 3, cy + 8, cw - 6, 2, SDL_Color{160, 124, 78, 220});
        box(cx + 6, cy - 4, 8, 4, SDL_Color{58, 42, 28, 255});
        box(cx + 6, cy - 4, 2, 4, SDL_Color{142, 140, 124, 255});
        box(cx, cy + 4, 3, ch - 4, SDL_Color{58, 42, 28, 255});
        box(cx + cw - 3, cy + 4, 3, ch - 4, SDL_Color{58, 42, 28, 255});
        box(cx + 2, cy + 2, 3, 2, SDL_Color{188, 184, 158, 255});
        box(cx + cw - 5, cy + 2, 3, 2, SDL_Color{188, 184, 158, 255});

        if (hit) {
            // Кровь течёт из-под чемодана и расползается по куртке.
            int seep = static_cast<int>(bloodT * 4.0f) + 1;
            box(px + 15, floorY - 52, 22, 2 + seep,
                SDL_Color{126, 22, 32, 230});
            box(px + 12, floorY - 46, 6, 4 + static_cast<int>(bloodT * 10.0f),
                SDL_Color{138, 26, 36, 210});
            box(px + 34, floorY - 46, 6, 3 + static_cast<int>(bloodT * 9.0f),
                SDL_Color{122, 22, 32, 200});
            box(px + 20, floorY - 40, 12, 3 + static_cast<int>(bloodT * 6.0f),
                SDL_Color{148, 30, 40, 190});
            box(px + 24, floorY - 32, 4, 5, SDL_Color{112, 18, 28, 200});
            box(px + 6, floorY - 48, 3, 8 + static_cast<int>(bloodT * 6.0f),
                SDL_Color{120, 20, 30, 180});
            box(px + 43, floorY - 48, 3, 6 + static_cast<int>(bloodT * 6.0f),
                SDL_Color{120, 20, 30, 180});
        }
    } else if (deathCause == DEATH_BAT || blast) {
        // Смерть от братка с битой, гиганта на парковке или взрыва гранаты:
        // удар сзади сносит Коляну голову.
        float u = clampf((t - 0.10f) / 0.85f, 0.0f, 1.0f);
        float impact = clampf((t - 0.95f) / 0.12f, 0.0f, 1.0f);
        float jt = clampf((t - 0.95f) / 0.30f, 0.0f, 1.0f);
        float jolt = -std::sin(jt * 3.14159265f) * 6.0f;
        float detach = clampf((t - 0.95f) / 0.70f, 0.0f, 1.0f);
        bool hit = (t >= 0.95f);
        // голова остаётся в кадре, а тело оседает вниз — между шеей и головой
        // появляется хорошо читаемый провал.
        int bodyDrop = static_cast<int>(18.0f * detach);

        int px = panel.x + 23 + static_cast<int>(jolt);
        int py = panel.y + 14;
        int headX = px - static_cast<int>(12.0f * detach);
        int headY = py - static_cast<int>(6.0f * detach);

        const SDL_Color skin{238, 190, 150, 255};
        const SDL_Color skinShade{206, 156, 122, 255};
        const SDL_Color hair{62, 40, 30, 255};

        // плечи и шарф — после удара тело оседает
        box(px - 14, py + 56 + bodyDrop, 82, 20, SDL_Color{52, 84, 148, 255});
        box(px - 14, py + 56 + bodyDrop, 82, 4, SDL_Color{190, 58, 62, 255});
        box(px + 18, py + 54 + bodyDrop, 32, 6, SDL_Color{190, 58, 62, 255});

        // шея: до удара целая, после — кровавый обрубок
        if (!hit) {
            box(px + 30, py + 46, 16, 12, skinShade);
        } else {
            box(px + 30, py + 42 + bodyDrop, 16, 12, SDL_Color{126, 24, 34, 255});
            box(px + 32, py + 42 + bodyDrop, 12, 3,
                SDL_Color{232, 220, 200, 255});
            box(px + 33, py + 45 + bodyDrop, 3, 2,
                SDL_Color{180, 40, 48, 255});
            box(px + 41, py + 45 + bodyDrop, 3, 2,
                SDL_Color{180, 40, 48, 255});
            // кровь стекает по обрубку
            box(px + 31, py + 50 + bodyDrop, 2, 4, SDL_Color{150, 28, 38, 220});
            box(px + 43, py + 49 + bodyDrop, 1, 3, SDL_Color{140, 26, 36, 200});
        }

        // голова в профиль: после удара отлетает влево-вверх
        box(headX, headY, 52, 50, skin);
        box(headX + 3, headY + 42, 46, 9, skin);
        fillTriangle(headX, headY + 24, headX - 7, headY + 31,
                     headX, headY + 35, skinShade);
        box(headX - 3, headY - 5, 58, 14, hair);
        box(headX + 38, headY - 2, 16, 44, hair);
        box(headX + 34, headY + 4, 6, 12, hair);
        box(headX + 40, headY + 22, 9, 11, skinShade);
        box(headX + 42, headY + 25, 4, 5, hair);
        box(headX + 7, headY + 15, 13, 2, hair);

        if (impact < 0.5f) {
            box(headX + 8, headY + 19, 11, 5, SDL_Color{248, 246, 240, 255});
            box(headX + 10, headY + 20, 3, 3, SDL_Color{30, 22, 24, 255});
        } else {
            SDL_SetRenderDrawColor(ren, 56, 16, 24, 255);
            SDL_RenderDrawLine(ren, headX + 8, headY + 18, headX + 19, headY + 24);
            SDL_RenderDrawLine(ren, headX + 19, headY + 18, headX + 8, headY + 24);
            SDL_RenderDrawLine(ren, headX + 8, headY + 19, headX + 18, headY + 24);
            SDL_RenderDrawLine(ren, headX + 9, headY + 18, headX + 19, headY + 23);
        }

        if (impact > 0.2f) {
            box(headX + 4, headY + 38, 16, 7, SDL_Color{90, 20, 28, 255});
            box(headX + 6, headY + 38, 3, 2, SDL_Color{240, 236, 226, 255});
            box(headX + 11, headY + 38, 2, 2, SDL_Color{240, 236, 226, 255});
        } else {
            box(headX + 6, headY + 41, 12, 2, SDL_Color{150, 72, 72, 255});
        }

        // рваный срез шеи на отлетевшей голове
        if (hit) {
            box(headX + 24, headY + 47, 20, 4, SDL_Color{126, 24, 34, 255});
            box(headX + 30, headY + 47, 7, 2, SDL_Color{232, 220, 200, 255});
            box(headX + 26, headY + 50, 2, 5, SDL_Color{128, 24, 34, 210});
            box(headX + 38, headY + 50, 1, 4, SDL_Color{120, 22, 32, 190});
        }

        // кровь хлещет из обрубка шеи
        if (hit) {
            int nx = px + 38;
            int ny = py + 42 + bodyDrop;
            float fade = clampf(1.0f - (t - 1.10f) / 1.20f, 0.0f, 1.0f);
            for (int i = 0; i < 9; ++i) {
                float a = 3.35f + i * 0.22f;
                int len = 8 + static_cast<int>(13.0f * impact) +
                          static_cast<int>(2.0f * std::sin(t * 24.0f + i));
                SDL_SetRenderDrawColor(ren, 196, 34, 44,
                                       static_cast<Uint8>(220 * fade));
                SDL_RenderDrawLine(ren, nx, ny,
                                   nx + static_cast<int>(std::cos(a) * len),
                                   ny + static_cast<int>(std::sin(a) * len));
            }
            for (int i = 0; i < 5; ++i) {
                int dx = ((i * 7 + 3) % 25) - 12;
                int dy = static_cast<int>(std::fmod(t * 46.0f + i * 9.0f, 26.0f));
                SDL_SetRenderDrawColor(ren, 170, 28, 38,
                                       static_cast<Uint8>(210 * fade));
                SDL_Rect drop{nx + dx, ny + dy, 2, 3};
                SDL_RenderFillRect(ren, &drop);
            }
        }

        // бита сама летит по дуге от правого верхнего угла к затылку
        int startX = panel.x + 112, startY = panel.y - 12;
        int ctrlX = panel.x + 94, ctrlY = panel.y - 14;
        int endX = px + 46, endY = py + 10;
        float inv = 1.0f - u;
        int hx = static_cast<int>(inv * inv * startX + 2.0f * inv * u * ctrlX +
                                  u * u * endX);
        int hy = static_cast<int>(inv * inv * startY + 2.0f * inv * u * ctrlY +
                                  u * u * endY);
        // после удара бита отлетает, выпуская голову
        float retract = clampf((t - 1.02f) / 0.45f, 0.0f, 1.0f);
        hx += static_cast<int>(18.0f * retract);
        hy -= static_cast<int>(6.0f * retract);
        if (u >= 1.0f && retract <= 0.0f) {
            hx += static_cast<int>(std::sin(t * 55.0f));
            hy += static_cast<int>(std::cos(t * 47.0f));
        }

        // бита крупным планом: тонкая рукоять с набалдашником и толстый боёк
        int batMidX = hx - 13, batMidY = hy + 1;
        int batTipX = hx - 42, batTipY = hy + 6;
        box(hx - 1, hy - 3, 4, 7, SDL_Color{72, 44, 22, 255});
        limb(hx, hy, batMidX, batMidY, 7, SDL_Color{92, 56, 28, 255});
        limb(batMidX, batMidY, batTipX, batTipY, 13, SDL_Color{158, 102, 50, 255});
        limb(batMidX, batMidY - 1, batTipX + 4, batTipY - 2, 4,
             SDL_Color{198, 140, 74, 255});
        box(batTipX - 2, batTipY - 7, 4, 14, SDL_Color{118, 74, 36, 255});

        if (impact > 0.0f) {
            float ia = clampf(1.0f - (t - 1.05f) / 0.35f, 0.0f, 1.0f);
            // кровь на бойке
            box(batTipX + 3, batTipY - 6, 10, 8, SDL_Color{150, 30, 40, 235});
            box(batTipX + 5, batTipY - 8, 5, 2, SDL_Color{170, 36, 46, 235});
            int cx = px + 46, cy = py + 8;
            SDL_SetRenderDrawColor(ren, 255, 238, 150,
                                   static_cast<Uint8>(220 * ia));
            for (int i = 0; i < 8; ++i) {
                float a = i * 0.785398f;
                int len = 6 + static_cast<int>(10.0f * impact);
                SDL_RenderDrawLine(ren, cx, cy,
                                   cx + static_cast<int>(std::cos(a) * len),
                                   cy + static_cast<int>(std::sin(a) * len));
            }
        } else if (u > 0.25f) {
            // след движения биты
            SDL_SetRenderDrawColor(ren, 230, 210, 180, 55);
            SDL_RenderDrawLine(ren, hx - 32, hy - 24, hx - 12, hy - 3);
            SDL_RenderDrawLine(ren, hx - 20, hy - 6, hx - 3, hy + 6);
        }
    } else {
        // Смерть от добермана: пёс сбивает верхнюю часть Коляна,
        // а внутренняя рамка постепенно заливается кровью по частям.
        float u = clampf((t - 0.10f) / 0.80f, 0.0f, 1.0f);
        float impact = clampf((t - 0.90f) / 0.12f, 0.0f, 1.0f);
        float detach = clampf((t - 0.90f) / 0.65f, 0.0f, 1.0f);
        bool hit = (t >= 0.90f);
        float jt = clampf((t - 0.90f) / 0.30f, 0.0f, 1.0f);
        int jolt = static_cast<int>(-std::sin(jt * 3.14159265f) * 5.0f);

        int px = panel.x + 22 + jolt;
        int py = panel.y + 18;

        const SDL_Color skin{238, 190, 150, 255};
        const SDL_Color skinShade{206, 156, 122, 255};
        const SDL_Color hair{62, 40, 30, 255};

        // нижняя часть Коляна остаётся стоять
        box(px - 6, py + 56, 52, 22, SDL_Color{52, 84, 148, 255});
        box(px - 6, py + 56, 52, 4, SDL_Color{190, 58, 62, 255});
        if (hit) {
            box(px + 14, py + 44, 20, 12, SDL_Color{126, 24, 34, 255});
            box(px + 16, py + 44, 16, 3, SDL_Color{232, 220, 200, 255});
            box(px + 18, py + 47, 3, 2, SDL_Color{180, 40, 48, 255});
            box(px + 27, py + 47, 3, 2, SDL_Color{180, 40, 48, 255});
            box(px + 15, py + 50, 2, 6, SDL_Color{150, 28, 38, 220});
            box(px + 31, py + 49, 1, 5, SDL_Color{140, 26, 36, 200});
        } else {
            box(px + 14, py + 44, 20, 12, skinShade);
        }

        // верхняя часть: до удара на месте, после — отлетает влево-вверх
        int ux = px - static_cast<int>(30.0f * detach);
        int uy = py - static_cast<int>(22.0f * detach);
        if (!hit) {
            ux = px;
            uy = py;
        }
        box(ux - 2, uy + 38, 44, 16, SDL_Color{52, 84, 148, 255});
        box(ux - 2, uy + 38, 44, 4, SDL_Color{190, 58, 62, 255});
        box(ux + 4, uy + 8, 30, 30, skin);
        box(ux + 4, uy + 34, 26, 6, skinShade);
        fillTriangle(ux + 4, uy + 18, ux - 3, uy + 24, ux + 4, uy + 28,
                     skinShade);
        box(ux + 1, uy + 3, 34, 8, hair);
        box(ux + 30, uy + 8, 8, 24, hair);
        box(ux + 3, uy + 6, 8, 3, hair);
        if (impact < 0.5f) {
            box(ux + 9, uy + 15, 8, 5, SDL_Color{248, 246, 240, 255});
            box(ux + 11, uy + 16, 3, 3, SDL_Color{30, 22, 24, 255});
        } else {
            SDL_SetRenderDrawColor(ren, 56, 16, 24, 255);
            SDL_RenderDrawLine(ren, ux + 9, uy + 15, ux + 16, uy + 20);
            SDL_RenderDrawLine(ren, ux + 16, uy + 15, ux + 9, uy + 20);
        }
        if (hit) {
            box(ux + 18, uy + 44, 18, 4, SDL_Color{126, 24, 34, 255});
            box(ux + 22, uy + 44, 8, 2, SDL_Color{232, 220, 200, 255});
        }

        // доберман бросается справа и сбивает верхнюю часть
        int dogX = panel.x + 104 - static_cast<int>(u * 30.0f);
        int dogY = panel.y + 40;
        const SDL_Color fur{34, 28, 30, 255};
        const SDL_Color furLight{62, 50, 48, 255};
        const SDL_Color tan{126, 86, 52, 255};

        box(dogX, dogY, 30, 18, fur);
        box(dogX + 4, dogY + 12, 22, 6, furLight);
        box(dogX + 3, dogY + 18, 5, 12, fur);
        box(dogX + 11, dogY + 18, 5, 12, fur);
        box(dogX + 21, dogY + 18, 5, 12, fur);
        box(dogX + 28, dogY - 8, 5, 12, fur);
        box(dogX + 29, dogY - 10, 4, 3, furLight);
        box(dogX - 12, dogY - 2, 16, 14, fur);
        box(dogX - 9, dogY - 8, 4, 7, fur);
        box(dogX - 2, dogY - 8, 4, 7, fur);
        box(dogX - 11, dogY - 1, 14, 3, tan);

        int jaw = hit ? 4 : (6 + static_cast<int>(std::sin(t * 30.0f)));
        box(dogX - 16, dogY + 2, 6, 4, fur);
        box(dogX - 16, dogY + 2 + jaw, 6, 4, fur);
        box(dogX - 15, dogY + 5, 4, 1, SDL_Color{240, 236, 226, 255});
        box(dogX - 15, dogY + 1 + jaw, 4, 1, SDL_Color{240, 236, 226, 255});
        box(dogX - 6, dogY + 1, 2, 2, SDL_Color{240, 60, 52, 255});

        if (impact > 0.0f) {
            int nx = px + 22;
            int ny = py + 42;
            float fade = clampf(1.0f - (t - 1.05f) / 0.90f, 0.0f, 1.0f);
            for (int i = 0; i < 8; ++i) {
                float a = -0.4f + i * 0.75f;
                int len = 8 + static_cast<int>(14.0f * impact);
                SDL_SetRenderDrawColor(ren, 198, 32, 42,
                                       static_cast<Uint8>(220 * fade));
                SDL_RenderDrawLine(ren, nx, ny,
                                   nx + static_cast<int>(std::cos(a) * len),
                                   ny - static_cast<int>(std::sin(a) * len));
            }
        }

        // рамка изнутри краснеет по частям
        if (hit) {
            float stain = clampf((t - 0.95f) / 1.30f, 0.0f, 1.0f);
            static const int spots[][4] = {
                {5, 5, 22, 4},  {32, 5, 26, 4},  {63, 5, 27, 4},
                {5, 14, 4, 24}, {5, 44, 4, 22},  {5, 72, 4, 19},
                {86, 12, 4, 26}, {86, 44, 4, 24}, {86, 74, 4, 18},
                {12, 84, 24, 4}, {42, 84, 20, 4}, {68, 84, 22, 4},
                {16, 34, 9, 7}, {66, 52, 12, 8},  {28, 60, 8, 6},
                {50, 26, 7, 9}
            };
            const int total = static_cast<int>(sizeof(spots) / sizeof(spots[0]));
            for (int i = 0; i < total; ++i) {
                if (stain < static_cast<float>(i + 1) / total) continue;
                Uint8 a = static_cast<Uint8>(120 + 90 * ((i % 3) / 2.0f));
                box(panel.x + spots[i][0], panel.y + spots[i][1],
                    spots[i][2], spots[i][3], SDL_Color{116, 18, 28, a});
            }
        }
    }

    SDL_RenderSetClipRect(ren, nullptr);
}

void Game::drawGameOverScreen()
{
    SDL_SetRenderDrawColor(ren, 12, 3, 7, 195);
    SDL_RenderFillRect(ren, nullptr);

    SDL_SetRenderDrawColor(ren, 168, 62, 68, 150);
    SDL_Rect l1{64, 62, VIEW_W - 128, 1};
    SDL_Rect l2{64, 198, VIEW_W - 128, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 76, "ИГРА ОКОНЧЕНА", 3,
                              SDL_Color{232, 96, 92, 255});
    pixfont::drawTextCentered(ren, VIEW_W / 2, 120,
                              levelIndex == 7
                                  ? "КОЛЯН ПОГИБ НА КРЫШЕ ОСОБНЯКА"
                              : levelIndex == 6
                                  ? "КОЛЯН ПОГИБ В ЗАБРОШЕННОМ ОСОБНЯКЕ"
                              : levelIndex == 5
                                  ? "КОЛЯН ПОГИБ НА ЗАБРОШЕННОМ ВОКЗАЛЕ"
                                  : "КОЛЯН ПОГИБ В АПАРТАМЕНТАХ «ДАЙМОНД»", 1,
                              SDL_Color{218, 200, 190, 255});
    const char* causeText =
        (deathCause == DEATH_SPIDER)   ? "ПОСЛЕДНЯЯ ПРИЧИНА: ПАУК"
        : (deathCause == DEATH_BULLET) ? "ПОСЛЕДНЯЯ ПРИЧИНА: ПУЛЯ"
        : (deathCause == DEATH_DOBERMAN) ? "ПОСЛЕДНЯЯ ПРИЧИНА: ДОБЕРМАН"
        : (deathCause == DEATH_BOSS && levelIndex == 7)
                                       ? (roofStage == 4
                                              ? "ПОСЛЕДНЯЯ ПРИЧИНА: ЛЁХА"
                                              : "ПОСЛЕДНЯЯ ПРИЧИНА: ЭКЗОСКЕЛЕТ")
        : (deathCause == DEATH_BOSS)   ? "ПОСЛЕДНЯЯ ПРИЧИНА: ГИГАНТ С ПАРКОВКИ"
        : (deathCause == DEATH_GRENADE) ? "ПОСЛЕДНЯЯ ПРИЧИНА: ГРАНАТА"
        : (deathCause == DEATH_SUITCASE) ? "ПОСЛЕДНЯЯ ПРИЧИНА: ЧЕМОДАН С ПОТОЛКА"
        : (deathCause == DEATH_FALL)   ? "ПОСЛЕДНЯЯ ПРИЧИНА: ПАДЕНИЕ В ПРОПАСТЬ"
                                        : "ПОСЛЕДНЯЯ ПРИЧИНА: БРАТОК С БИТОЙ";
    SDL_Color causeCol =
        (deathCause == DEATH_SPIDER)   ? SDL_Color{196, 110, 166, 255}
        : (deathCause == DEATH_BULLET) ? SDL_Color{236, 196, 96, 255}
        : (deathCause == DEATH_DOBERMAN) ? SDL_Color{226, 90, 76, 255}
        : (deathCause == DEATH_BOSS)   ? SDL_Color{236, 118, 108, 255}
        : (deathCause == DEATH_GRENADE) ? SDL_Color{244, 168, 86, 255}
        : (deathCause == DEATH_SUITCASE) ? SDL_Color{196, 164, 112, 255}
        : (deathCause == DEATH_FALL)   ? SDL_Color{150, 136, 120, 255}
                                         : SDL_Color{206, 154, 96, 255};
    pixfont::drawTextCentered(ren, VIEW_W / 2, 138, causeText, 1, causeCol);

    std::string stats = "МОНСТРОВ ПОВЕРЖЕНО: " + std::to_string(kills) +
                        "   ОЧКИ: " + std::to_string(score);
    pixfont::drawTextCentered(ren, VIEW_W / 2, 160, stats, 1,
                              SDL_Color{180, 168, 152, 255});

    if (std::fmod(titleBlink, 1.15f) < 0.78f) {
        pixfont::drawTextCentered(ren, VIEW_W / 2, 210,
                                  touch.enabled ? "ЗАНОВО - СНАЧАЛА"
                                             : "R - ЗАНОВО", 2,
                                  SDL_Color{255, 226, 140, 255});
    }
}

} // namespace kolek
