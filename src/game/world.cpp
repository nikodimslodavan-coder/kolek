#include "game/game.h"
#include "core/math.h"
#include "data/levels.h"

namespace kolek {

void Game::resetWorld(int index)
{
    secretDoorActive = false;
    secretDoor = RectF{};
    bossDefeated = false;

    levelIndex = std::max(0, std::min(index, LEVEL_COUNT - 1));
    lvl.load(LEVEL_MAPS[levelIndex]);

    // Крыша: первый этап — экзоскелет, затем волны братков и Лёха.
    roofStage = (levelIndex == 7) ? 1 : 0;
    roofExoDead = false;
    roofMaskPlayed = false;
    roofMaskThud = false;
    maskTimer = 0;
    caseTimer = 0;
    slideInLevel = false;
    slideResumeStage = 0;

    player = Body{};
    player.w = 10;
    player.h = PLAYER_H;
    player.x = lvl.spawnPX;
    player.y = lvl.spawnPY;
    player.facing = 1;
    player.airJumps = 1;

    // кубки
    cups.clear();
    for (int ty = 0; ty < lvl.h; ++ty)
        for (int tx = 0; tx < lvl.w; ++tx)
            if (lvl.at(tx, ty) == 'K') cups.push_back(CupItem{tx, ty, false});
    cupsGot = 0;
    if (levelIndex == 0) {
        score = 0;
        nextLifeScore = LIFE_BONUS_SCORE;
    }
    popups.clear();

    // дверь
    door = RectF{};
    int dx0 = lvl.w, dx1 = -1, dy0 = lvl.h, dy1 = -1;
    for (int ty = 0; ty < lvl.h; ++ty) {
        for (int tx = 0; tx < lvl.w; ++tx) {
            if (lvl.at(tx, ty) == 'D') {
                dx0 = std::min(dx0, tx);
                dx1 = std::max(dx1, tx);
                dy0 = std::min(dy0, ty);
                dy1 = std::max(dy1, ty);
            }
        }
    }
    if (dx1 >= 0) {
        // Все двери — как на первом уровне: два тайла в ширину и три в
        // высоту. Маркер `D` может занимать две клетки, поэтому высоту
        // задаём явно и прижимаем дверь к полу.
        door.x = dx0 * TILE;
        door.w = (dx1 - dx0 + 1) * TILE;
        door.h = 3 * TILE;
        door.y = (dy1 + 1) * TILE - door.h;
    }
    // На парковке роль двери играет джип: зона посадки у его борта.
    if (levelIndex == 3) {
        door.x = JEEP_X;
        door.y = 17 * TILE - JEEP_DOOR_H;
        door.w = JEEP_W;
        door.h = JEEP_DOOR_H;
    }

    // украшения: девять случайных тайлов на твёрдом полу, по три каждого вида.
    // На парковке с боссом и на крыше особняка обычных наград нет — только
    // бой; бриллианты выпадают отдельно, уже из поверженного босса.
    jewelry.clear();
    if (levelIndex != 3 && levelIndex != 7) {
    std::vector<RectF> spots;
    std::vector<RectF> raised;
    for (int ty = 1; ty < lvl.h; ++ty) {
        for (int tx = 0; tx < lvl.w; ++tx) {
            // На вокзале под провалами в путях — глухой тоннель: ни монстров,
            // ни наград там быть не должно.
            if (levelIndex == 5 && ty >= 19) continue;
            if (lvl.at(tx, ty) != '.') continue;
            if (!lvl.solid(tx, ty + 1)) continue;
            float jx = tx * 16.0f + 3.0f;
            float jy = ty * 16.0f + 4.0f;
            if (std::fabs(jx - player.x) < 64.0f &&
                std::fabs(jy - player.y) < 96.0f) continue;
            if (door.w > 0.0f &&
                overlapRect(jx - 8.0f, jy - 8.0f, 28.0f, 24.0f,
                            door.x - 24.0f, door.y - 24.0f,
                            door.w + 48.0f, door.h + 48.0f)) continue;
            bool nearCup = false;
            for (const CupItem& c : cups)
                if (std::abs(c.tx - tx) <= 2 && std::abs(c.ty - ty) <= 2)
                    nearCup = true;
            if (nearCup) continue;
            auto nearAny = [&](const std::vector<RectF>& v) {
                for (const RectF& s : v)
                    if (std::fabs(s.x - jx) < 48.0f &&
                        std::fabs(s.y - jy) < 28.0f) return true;
                return false;
            };
            if (nearAny(spots) || nearAny(raised)) continue;
            RectF spot{jx, jy, 11.0f, 10.0f};
            // В вестибюле часть наград лежит на верхних платформах: за ними
            // нужно прыгать, поэтому такие места выбираем в первую очередь.
            if (levelIndex == 2 && ty <= lvl.h - 8)
                raised.push_back(spot);
            else
                spots.push_back(spot);
        }
    }
    auto shuffleSpots = [&](std::vector<RectF>& v) {
        for (size_t i = v.size(); i > 1; --i) {
            size_t j = static_cast<size_t>(rndf(rngState, 0.0f,
                                                static_cast<float>(i)));
            if (j >= i) j = i - 1;
            std::swap(v[i - 1], v[j]);
        }
    };
    shuffleSpots(spots);
    shuffleSpots(raised);

    std::vector<RectF> chosen;
    size_t ri = 0;
    if (levelIndex == 2)
        for (; ri < raised.size() && chosen.size() < 3; ++ri)
            chosen.push_back(raised[ri]);
    for (size_t i = 0; i < spots.size() && chosen.size() < 9; ++i)
        chosen.push_back(spots[i]);
    for (; ri < raised.size() && chosen.size() < 9; ++ri)
        chosen.push_back(raised[ri]);

    for (size_t i = 0; i < chosen.size(); ++i) {
        Jewel jw;
        jw.x = chosen[i].x;
        jw.y = chosen[i].y;
        jw.type = static_cast<int>(i % 3);
        jw.phase = rndf(rngState, 0.0f, 6.28f);
        jewelry.push_back(jw);
    }
    }

    // декор стен
    decor.clear();
    auto D = [&](int tx, int ty, DecorType t) { decor.push_back(Decor{tx, ty, static_cast<int>(t)}); };

    if (levelIndex == 0) {
        const int gWin[][2] = {{6,9},{22,9},{43,9},{59,9},{71,9},{86,9},{107,9},{121,9},{137,9},{151,9}};
        for (auto& p : gWin) D(p[0], p[1], DEC_WINDOW);
        const int gPaint[][2] = {{11,10},{18,10},{25,10},{34,10},{64,10},{80,10},{93,10},{112,10},{127,10},{141,10},{148,10}};
        for (int i = 0; i < static_cast<int>(sizeof(gPaint) / sizeof(gPaint[0])); ++i)
            if (i % 2 == 0) D(gPaint[i][0], gPaint[i][1], DEC_PAINTING);
        const int gSconce[][2] = {{2,11},{15,11},{30,11},{32,11},{52,11},{56,11},{75,11},{79,11},
                                  {102,11},{105,11},{131,11},{134,11},{144,11},{146,11},{155,11}};
        for (auto& p : gSconce) D(p[0], p[1], DEC_SCONCE);
        const int gChand[][2] = {{9,8},{28,8},{39,8},{68,8},{95,8},{116,8},{140,8}};
        for (auto& p : gChand) D(p[0], p[1], DEC_CHANDELIER);
        const int gShelf[][2] = {{33,12},{56,12},{81,12},{100,12},{125,12}};
        for (auto& p : gShelf) D(p[0], p[1], DEC_SHELF);
        D(146, 12, DEC_CLOCK);

        const int uWin[][2] = {{5,2},{12,2},{20,2},{33,2},{42,2},{57,2},{64,2},{76,2},
                               {91,2},{99,2},{112,2},{120,2},{129,2},{146,2},{154,2}};
        for (auto& p : uWin) D(p[0], p[1], DEC_WINDOW);
        const int uPaint[][2] = {{8,5},{16,5},{24,5},{31,5},{53,5},{68,5},{80,5},{87,5},
                                 {103,5},{116,5},{126,5},{138,5},{150,5}};
        for (int i = 0; i < static_cast<int>(sizeof(uPaint) / sizeof(uPaint[0])); ++i)
            if (i % 2 == 0) D(uPaint[i][0], uPaint[i][1], DEC_PAINTING);
        const int uSconce[][2] = {{2,6},{10,6},{18,6},{29,6},{35,6},{51,6},{60,6},{72,6},
                                  {85,6},{97,6},{110,6},{123,6},{131,6},{144,6},{156,6}};
        for (auto& p : uSconce) D(p[0], p[1], DEC_SCONCE);
        const int uChand[][2] = {{7,0},{22,0},{37,0},{50,0},{63,0},{83,0},{95,0},{117,0},{127,0},{150,0}};
        for (auto& p : uChand) D(p[0], p[1], DEC_CHANDELIER);
        const int uShelf[][2] = {{30,5},{55,5},{94,5}};
        for (auto& p : uShelf) D(p[0], p[1], DEC_SHELF);
        D(22, 5, DEC_MIRROR);
        D(66, 5, DEC_MIRROR);
    } else if (levelIndex == 1) {
        // Второй уровень — технический этаж: вместо картин и канделябров
        // развешиваем аварийные лампы, вентиляцию, щиты, трубы и стремянки.
        auto free = [&](int tx, int ty) {
            return lvl.at(tx, ty) == '.';
        };
        const int bandTop[] = {1, 9, 18, 26};     // под перекрытием
        const int bandFloor[] = {8, 15, 25, 32};  // пол этажа
        for (int b = 0; b < 4; ++b) {
            const int top = bandTop[b];
            const int floor = bandFloor[b];
            for (int tx = 3; tx < lvl.w - 3; ++tx) {
                if (tx % 12 == 4 && free(tx, top))
                    D(tx, top, DEC_EMERGENCY);
                if (tx % 17 == 8 && free(tx, top + 1))
                    D(tx, top + 1, DEC_VENT);
                if (tx % 21 == 5 && free(tx, top + 2))
                    D(tx, top + 2, DEC_BOX);
                if (tx % 25 == 15 && free(tx, top + 3))
                    D(tx, top + 3, DEC_SIGN);
                if (tx % 19 == 11 && free(tx, top + 1) && free(tx, top + 2) &&
                    free(tx, top + 3) && free(tx, top + 4))
                    D(tx, top + 1, DEC_PIPE);
                if (tx % 23 == 17 && free(tx, top + 4))
                    D(tx, top + 4, DEC_CABLE);
                if (tx % 15 == 7 && free(tx, floor - 2) && free(tx, floor - 1))
                    D(tx, floor - 2, DEC_STEPLADDER);
            }
        }
    } else if (levelIndex == 2) {
        // Третий уровень — парадный вестибюль: люстры, портреты, бра,
        // зеркала и напольные часы.
        auto free = [&](int tx, int ty) {
            return lvl.at(tx, ty) == '.';
        };
        for (int tx = 3; tx < lvl.w - 3; ++tx) {
            if (tx % 13 == 5 && free(tx, 1))
                D(tx, 1, DEC_CHANDELIER);
            if (tx % 9 == 3 && free(tx, 8))
                D(tx, 8, DEC_SCONCE);
            if (tx % 15 == 7 && free(tx, 7))
                D(tx, 7, DEC_PAINTING);
            if (tx % 27 == 16 && free(tx, 5))
                D(tx, 5, DEC_WINDOW);
            if (tx % 34 == 11 && free(tx, 4))
                D(tx, 4, DEC_MIRROR);
            if (tx % 41 == 23 && free(tx, 9))
                D(tx, 9, DEC_CLOCK);
        }
    } else if (levelIndex == 6) {
        // Седьмой уровень — заброшенный особняк: пыльные люстры, портреты
        // предков, разбитые окна, зеркала и высокие часы на пяти этажах.
        auto free = [&](int tx, int ty) {
            return lvl.at(tx, ty) == '.';
        };
        for (int fi = 0; fi < MANSION_FLOOR_COUNT; ++fi) {
            int floorRow = MANSION_FLOOR_ROWS[fi];
            int roomTop = (fi == 0) ? 1 : MANSION_FLOOR_ROWS[fi - 1] + 1;
            int roomBottom = floorRow - 1;
            for (int tx = 3; tx < lvl.w - 3; ++tx) {
                if (tx % 14 == 4 && free(tx, roomTop + 1))
                    D(tx, roomTop + 1, DEC_CHANDELIER);
                if (tx % 17 == 9 && free(tx, roomBottom - 4))
                    D(tx, roomBottom - 4, DEC_WINDOW);
                if (tx % 11 == 6 && free(tx, roomBottom - 1))
                    D(tx, roomBottom - 1, DEC_PAINTING);
                if (tx % 9 == 2 && free(tx, roomBottom))
                    D(tx, roomBottom, DEC_SCONCE);
                if (fi % 2 == 0 && tx % 31 == 15 &&
                    free(tx, roomBottom - 2))
                    D(tx, roomBottom - 2, DEC_CLOCK);
                if (fi % 2 == 1 && tx % 29 == 13 &&
                    free(tx, roomBottom - 2))
                    D(tx, roomBottom - 2, DEC_MIRROR);
                if (tx % 37 == 21 && free(tx, roomBottom - 2))
                    D(tx, roomBottom - 2, DEC_SHELF);
            }
        }
    }

    // Три этажа: базовый декор второго этажа повторяем вниз на 17 и 34 ряда.
    // У технического этажа декор уже расставлен по всем четырём полосам,
    // поэтому дублировать его не нужно.
    if (levelIndex == 0) {
        const size_t n = decor.size();
        // первый этаж — полная копия
        for (size_t i = 0; i < n; ++i)
            decor.push_back(Decor{decor[i].tx, decor[i].ty + 17, decor[i].type});
        // подвал — без окон, портретов и зеркал; он вдвое ниже, поэтому
        // украшения, вылезающие за его пол, отбрасываем
        for (size_t i = 0; i < n; ++i) {
            int t = decor[i].type;
            if (t == DEC_WINDOW || t == DEC_PAINTING || t == DEC_MIRROR) continue;
            int by = decor[i].ty + 34;
            if (by > lvl.h - 3) continue;
            decor.push_back(Decor{decor[i].tx, by, t});
        }
    }

    // Декор не должен накладываться на ступени, лестницы, дверь, кубки и
    // другие украшения. У каждого элемента считаем реальную рамку рисунка
    // в пикселях и оставляем только те, что ни с чем не пересекаются.
    auto decorPixels = [](const Decor& d) -> SDL_Rect {
        switch (d.type) {
            case DEC_WINDOW:     return SDL_Rect{d.tx * 16 - 3, d.ty * 16 - 2, 40, 57};
            case DEC_PAINTING:   return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 2, 32, 38};
            case DEC_SCONCE:     return SDL_Rect{d.tx * 16 + 4, d.ty * 16 - 2, 8, 18};
            case DEC_CHANDELIER: return SDL_Rect{d.tx * 16 - 6, d.ty * 16 + 16, 28, 19};
            case DEC_SHELF:      return SDL_Rect{d.tx * 16, d.ty * 16 - 32, 48, 48};
            case DEC_MIRROR:     return SDL_Rect{d.tx * 16 - 2, d.ty * 16, 26, 37};
            case DEC_CLOCK:      return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 2, 26, 50};
            case DEC_EMERGENCY:  return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 2, 20, 18};
            case DEC_STEPLADDER: return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 2, 20, 34};
            case DEC_PIPE:       return SDL_Rect{d.tx * 16 - 4, d.ty * 16 - 2, 24, 56};
            case DEC_VENT:       return SDL_Rect{d.tx * 16 - 1, d.ty * 16 - 2, 18, 16};
            case DEC_BOX:        return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 2, 22, 34};
            case DEC_SIGN:       return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 2, 30, 18};
            case DEC_CABLE:      return SDL_Rect{d.tx * 16 - 2, d.ty * 16 - 8, 20, 28};
            default:             return SDL_Rect{d.tx * 16, d.ty * 16, 16, 16};
        }
    };
    auto hitRect = [](const SDL_Rect& a, const SDL_Rect& b) {
        return a.x < b.x + b.w && b.x < a.x + a.w &&
               a.y < b.y + b.h && b.y < a.y + a.h;
    };

    std::vector<Decor> keptDecor;
    std::vector<SDL_Rect> keptRects;
    for (const Decor& d : decor) {
        SDL_Rect r = decorPixels(d);
        bool blocked = false;

        // Ступени и лестницы.
        for (int ty = r.y / TILE; ty <= (r.y + r.h - 1) / TILE && !blocked; ++ty) {
            for (int tx = r.x / TILE; tx <= (r.x + r.w - 1) / TILE; ++tx) {
                char c = lvl.at(tx, ty);
                if (c == 'S' || c == 'L') {
                    blocked = true;
                    break;
                }
            }
        }

        // Дверь.
        if (!blocked && door.w > 0.0f) {
            SDL_Rect dr{static_cast<int>(door.x), static_cast<int>(door.y),
                        static_cast<int>(door.w), static_cast<int>(door.h)};
            if (hitRect(r, dr)) blocked = true;
        }

        // Кубки.
        for (const CupItem& c : cups) {
            if (blocked) break;
            SDL_Rect cr{c.tx * 16, c.ty * 16, 16, 16};
            if (hitRect(r, cr)) blocked = true;
        }

        // Другой декор.
        for (const SDL_Rect& q : keptRects) {
            if (hitRect(r, q)) {
                blocked = true;
                break;
            }
        }

        if (!blocked) {
            keptDecor.push_back(d);
            keptRects.push_back(r);
        }
    }
    decor.swap(keptDecor);

    // ковры
    rugs.clear();
    if (levelIndex == 0) {
        rugs.push_back(RectF{2 * 16.f, 240.f, 12 * 16.f, 6.f});
        rugs.push_back(RectF{61 * 16.f, 240.f, 11 * 16.f, 6.f});
        rugs.push_back(RectF{138 * 16.f, 240.f, 17 * 16.f, 6.f});
        rugs.push_back(RectF{6 * 16.f, 128.f, 7 * 16.f, 5.f});
        rugs.push_back(RectF{56 * 16.f, 128.f, 7 * 16.f, 5.f});
        rugs.push_back(RectF{115 * 16.f, 128.f, 8 * 16.f, 5.f});
    } else if (levelIndex == 1) {
        const int groundRugs[] = {4, 44, 76, 124};
        for (int x : groundRugs) rugs.push_back(RectF{x * 16.f, 240.f, 9 * 16.f, 6.f});
        const int upperRugs[] = {6, 36, 80, 120};
        for (int x : upperRugs) rugs.push_back(RectF{x * 16.f, 128.f, 8 * 16.f, 5.f});
    } else if (levelIndex == 2) {
        // Вестибюль: одна длинная ковровая дорожка, разбитая пропастями.
        const int runX[] = {4, 24, 58, 105, 150, 205};
        const int runW[] = {14, 16, 20, 15, 20, 19};
        const float floorTop = (lvl.h - 6) * TILE;
        for (int i = 0; i < 6; ++i)
            rugs.push_back(RectF{runX[i] * 16.f, floorTop, runW[i] * 16.f, 6.f});
    } else if (levelIndex == 6) {
        // Особняк: ковровые дорожки на каждом этаже.
        for (int fi = 0; fi < MANSION_FLOOR_COUNT; ++fi) {
            float floorTop = MANSION_FLOOR_ROWS[fi] * 16.0f;
            const int rugX[] = { 16, 34, 52 };
            for (int x : rugX)
                rugs.push_back(RectF{x * 16.f, floorTop, 10 * 16.f, 6.f});
        }
    }

    // ковры: этажи повторяются со сдвигом 272 px, подвал — только напольные
    if (levelIndex == 0 || levelIndex == 1) {
        const size_t n = rugs.size();
        for (size_t i = 0; i < n; ++i)
            rugs.push_back(RectF{rugs[i].x, rugs[i].y + 272.0f, rugs[i].w, rugs[i].h});
        if (levelIndex == 0) {
            // Подвал укорочен: ковры лежат на его полу, а не на прежнем 49-м ряду.
            const float basementFloorY = (lvl.h - 2) * TILE;
            for (size_t i = 0; i < n; ++i)
                if (rugs[i].y == 240.0f)
                    rugs.push_back(RectF{rugs[i].x, basementFloorY,
                                         rugs[i].w, rugs[i].h});
        }
    }

    // монстры
    monsters.clear();
    netMonsterId = 0;
    for (int ty = 0; ty < lvl.h; ++ty) {
        for (int tx = 0; tx < lvl.w; ++tx) {
            char c = lvl.at(tx, ty);
            if (c != 'z' && c != 'v' && c != 'n' && c != 'd' &&
                c != 'B' && c != 'g')
                continue;
            Monster m;
            m.type = (c == 'z') ? 0
                     : (c == 'v') ? 1
                     : (c == 'n') ? 2
                     : (c == 'B') ? 4
                     : (c == 'g') ? 5 : 3;
            m.seed = rndf(rngState, 0.0f, 6.28f);
            m.b.facing = (hash2(tx, ty) & 1u) ? 1 : -1;
            if (m.type == 4) {
                // Босс парковки: гигантский браток в восемь Колянов ростом,
                // стоит у джипа на асфальте и смотрит в сторону игрока.
                // На крыше особняка тот же босс в экзоскелете, но вдвое живучее.
                m.b.w = BOSS_W;
                m.b.h = BOSS_H;
                m.b.x = tx * 16.0f;
                int floorRow = ty;
                while (floorRow < lvl.h && !lvl.solid(tx, floorRow)) ++floorRow;
                m.b.y = (floorRow < lvl.h)
                            ? (floorRow * 16.0f - m.b.h)
                            : (ty * 16.0f + 16.0f - m.b.h);
                m.b.facing = -1;
                m.hp = m.maxHp = (levelIndex == 7) ? BOSS8_HP : BOSS_HP;
                m.throwCd = rndf(rngState, 0.9f, 1.7f);
            } else if (m.type == 0) {
                // паук: в полтора раза выше прежнего, юркий; живёт на потолке
                // своей комнаты и спускается к Коляну на паутине.
                m.b.w = 16;
                m.b.h = 18;
                m.b.x = tx * 16.0f;
                int ceilRow = ty - 1;
                while (ceilRow >= 0 && !lvl.solid(tx, ceilRow)) --ceilRow;
                m.b.y = (ceilRow >= 0) ? (ceilRow + 1) * 16.0f + 4.0f : 4.0f;
                m.ceilingY = m.b.y;
                m.webAnchorX = m.b.x + m.b.w * 0.5f;
                m.webAnchorY = m.b.y;
                m.hp = m.maxHp = 3;
            } else if (m.type == 5) {
                // Метатель гранат: сидит в оконном проломе на подоконнике,
                // никуда не ходит и бросает гранаты в сторону Коляна.
                m.b.w = 14;
                m.b.h = 26;
                m.b.x = tx * 16.0f + 1.0f;
                int floorRow = ty;
                while (floorRow < lvl.h && !lvl.solid(tx, floorRow) &&
                       !lvl.stepTile(tx, floorRow))
                    ++floorRow;
                m.b.y = (floorRow < lvl.h)
                            ? (floorRow * 16.0f - m.b.h)
                            : (ty * 16.0f + 16.0f - m.b.h);
                m.hp = m.maxHp = GRENADIER_HP;
                m.throwCd = rndf(rngState, 1.0f, 2.5f);
                m.b.facing = (tx < lvl.w / 2) ? 1 : -1;
            } else if (m.type == 3) {
                // доберман: длинный и низкий, хитбокс занижен — проходит
                // под высокими выстрелами и кусает за ноги.
                m.b.w = 24;
                m.b.h = 14;
                m.b.x = tx * 16.0f - 4.0f;
                int floorRow = ty;
                while (floorRow < lvl.h && !lvl.solid(tx, floorRow)) ++floorRow;
                m.b.y = (floorRow < lvl.h) ? (floorRow * 16.0f - m.b.h)
                                           : (ty * 16.0f + 16.0f - m.b.h);
                m.hp = m.maxHp = 2;
            } else {
                // братки: высокие, ищут пол под своей клеткой.
                m.b.w = 14;
                m.b.h = 26;
                m.b.x = tx * 16.0f + 1.0f;
                int floorRow = ty;
                while (floorRow < lvl.h && !lvl.solid(tx, floorRow)) ++floorRow;
                m.b.y = (floorRow < lvl.h) ? (floorRow * 16.0f - m.b.h)
                                           : (ty * 16.0f + 16.0f - m.b.h);
                if (m.type == 1) {
                    m.hp = m.maxHp = 4;
                } else {
                    m.hp = m.maxHp = 3;
                    m.throwCd = rndf(rngState, 0.5f, 2.0f);
                }
            }
            // С шестого уровня все монстры злее и крупнее: +75% здоровья и
            // +15% к габаритам. Рост считаем от ног, чтобы никто не повис в
            // воздухе; паука подвешиваем за прежнюю верхнюю точку. Босса
            // крыши не масштабируем: у него ровно удвоенное здоровье.
            const bool roofBoss = (levelIndex == 7 && m.type == 4);
            if (levelIndex >= 5 && !roofBoss) {
                m.hp = m.maxHp = std::max(
                    1, static_cast<int>(std::lround(m.hp * 1.75f)));
                float oldW = m.b.w;
                float feet = m.b.y + m.b.h;
                m.b.w *= 1.15f;
                m.b.h *= 1.15f;
                m.b.x -= (m.b.w - oldW) * 0.5f;
                if (m.type == 0) {
                    m.ceilingY = m.b.y;
                    m.webAnchorX = m.b.x + m.b.w * 0.5f;
                    m.webAnchorY = m.b.y;
                } else {
                    m.b.y = feet - m.b.h;
                }
            }

            m.homeX = m.b.x;
            m.homeY = m.b.y;
            m.netId = ++netMonsterId;
            monsters.push_back(m);
        }
    }

    mag = MAG_SIZE;
    reloading = false;
    shootCd = reloadTimer = standStill = muzzle = gunKick = 0;
    reloadDuration = RELOAD_FULL;
    prevSpacePressed = false;
    jumpEdge = false;

    parts.clear();
    tracers.clear();
    bullets.clear();
    grenades.clear();
    suitcases.clear();
    suitcaseTimer = 0;
    suitcaseSpot = 0;
    lights.clear();
    checkpoint = RectF{player.x, player.y, player.w, player.h};
    snapCamera();
    shake = hurtFlash = winDelay = 0;
    introTimer = 0;
    state = ST_PLAY;
}

int Game::spawnLootSpread(float cx, float feetY, const std::vector<int>& types)
{
    // Награды выпадают веером по полу вокруг места гибели: выбираем ближайшие
    // свободные точки, чтобы ничего не застряло в стене или вентблоке.
    if (lvl.w <= 0 || lvl.h <= 0) return 0;
    if (feetY <= 0.0f) feetY = (lvl.h - 2) * 16.0f;
    const float jy = feetY - 12.0f;

    std::vector<float> freeX;
    freeX.reserve(static_cast<size_t>(lvl.w) * 4);
    for (float px = 10.0f; px <= lvl.w * 16.0f - 10.0f; px += 4.0f) {
        if (!lvl.solidRect(px - 5.5f, jy, 11.0f, 12.0f))
            freeX.push_back(px);
    }

    int spawned = 0;
    for (int type : types) {
        if (freeX.empty()) break;
        size_t best = 0;
        float bestD = 1e30f;
        for (size_t i = 0; i < freeX.size(); ++i) {
            float d = std::fabs(freeX[i] - cx);
            if (d < bestD) {
                bestD = d;
                best = i;
            }
        }
        float px = freeX[best];
        freeX.erase(freeX.begin() + static_cast<int>(best));
        // Соседние точки убираем, чтобы награды не слипались в кучу.
        for (size_t i = 0; i < freeX.size();) {
            if (std::fabs(freeX[i] - px) < 12.0f)
                freeX.erase(freeX.begin() + static_cast<int>(i));
            else
                ++i;
        }

        Jewel jw;
        jw.x = px - 5.5f;
        jw.y = jy;
        jw.type = type;
        jw.phase = rndf(rngState, 0.0f, 6.28f);
        jewelry.push_back(jw);

        SDL_Color c1 = SDL_Color{150, 225, 255, 255};
        SDL_Color c2 = SDL_Color{245, 252, 255, 255};
        if (type == 4) {
            c1 = SDL_Color{255, 208, 90, 255};
            c2 = SDL_Color{255, 244, 180, 255};
        } else if (type == 5) {
            c1 = SDL_Color{150, 220, 130, 255};
            c2 = SDL_Color{230, 255, 190, 255};
        } else if (type == 0) {
            c1 = SDL_Color{150, 205, 255, 255};
        } else if (type == 1) {
            c1 = SDL_Color{130, 240, 160, 255};
        } else if (type == 2) {
            c1 = SDL_Color{255, 210, 110, 255};
        }
        spawnSparkle(px, jy + 4.0f, 12, c1);
        spawnSparkle(px, jy + 4.0f, 6, c2);
        ++spawned;
    }
    return spawned;
}

int Game::spawnBossLoot(float cx, float feetY, int type)
{
    // На крыше из экзоскелета выпадают бриллианты, на парковке — слитки.
    const int drops = (type == 4) ? GOLD_DROPS : DIAMOND_DROPS;
    std::vector<int> types(static_cast<size_t>(drops), type);
    return spawnLootSpread(cx, feetY, types);
}

void Game::spawnLexaLoot(float cx, float feetY)
{
    // Из Лёхи выпадают пять бриллиантов, семь разных украшений и чемодан.
    // Чемодан кладём в список последним: подобрать его можно только когда
    // остальные награды уже собраны.
    std::vector<int> types;
    types.reserve(DIAMOND_DROPS + LEXA_JEWELS + 1);
    for (int i = 0; i < DIAMOND_DROPS; ++i) types.push_back(3);
    for (int i = 0; i < LEXA_JEWELS; ++i) types.push_back(i % 3);
    types.push_back(5);
    spawnLootSpread(cx, feetY, types);
}

void Game::spawnRoofFoe(int type, int tx, int ty)
{
    // Волны второго и третьего этапа: братки занимают площадки и пол
    // крыши, чтобы Коляну приходилось двигаться по всей арене.
    Monster m;
    m.type = type;
    m.seed = rndf(rngState, 0.0f, 6.28f);
    m.b.w = 14.0f;
    m.b.h = 26.0f;
    m.b.x = tx * 16.0f + 1.0f;
    int floorRow = ty;
    while (floorRow < lvl.h && !lvl.solid(tx, floorRow) &&
           !lvl.stepTile(tx, floorRow))
        ++floorRow;
    m.b.y = (floorRow < lvl.h) ? floorRow * 16.0f - m.b.h
                               : ty * 16.0f + 16.0f - m.b.h;
    m.b.facing = (tx < lvl.w / 2) ? 1 : -1;
    m.hp = m.maxHp = (type == 5) ? GRENADIER_HP : 3;
    // Как и прочие монстры поздних уровней: +75% здоровья и +15% размера.
    m.hp = m.maxHp = std::max(1, static_cast<int>(std::lround(m.hp * 1.75f)));
    float oldW = m.b.w;
    float feet = m.b.y + m.b.h;
    m.b.w *= 1.15f;
    m.b.h *= 1.15f;
    m.b.x -= (m.b.w - oldW) * 0.5f;
    m.b.y = feet - m.b.h;
    m.homeX = m.b.x;
    m.homeY = m.b.y;
    m.throwCd = rndf(rngState, 0.5f, 1.8f);
    m.netId = ++netMonsterId;
    monsters.push_back(m);

    SDL_Color c = (type == 5) ? SDL_Color{255, 168, 80, 255}
                              : SDL_Color{255, 110, 90, 255};
    spawnSparkle(m.b.x + m.b.w * 0.5f, m.b.y + 4.0f, 8, c);
}

void Game::beginRoofStage(int stage)
{
    roofStage = stage;
    if (stage == 2) {
        // Братки с пистолетами: двое на нижних досках, двое на средних.
        const int px[] = {6, 73, 22, 57};
        const int py[] = {14, 14, 8, 8};
        for (int i = 0; i < 4; ++i) spawnRoofFoe(2, px[i], py[i]);
        shake = std::max(shake, 0.18f);
    } else if (stage == 3) {
        // Метатели гранат занимают верхние площадки и центр пола.
        const int px[] = {15, 64, 39};
        const int py[] = {10, 10, 16};
        for (int i = 0; i < 3; ++i) spawnRoofFoe(5, px[i], py[i]);
        shake = std::max(shake, 0.22f);
    } else if (stage == 4) {
        // Финальный босс — сам Лёха. Ростом с Коляна, но с повадками
        // экзоскелета: 140 HP, скорость 97.5 px/s и четыре гранаты.
        Monster m;
        m.type = 4;
        m.lexa = true;
        m.b.w = 10.0f;
        m.b.h = PLAYER_H;
        m.b.x = 39 * 16.0f + 3.0f;
        int floorRow = 16;
        while (floorRow < lvl.h && !lvl.solid(39, floorRow)) ++floorRow;
        m.b.y = (floorRow < lvl.h ? floorRow * 16.0f
                                  : 17 * 16.0f) - m.b.h;
        m.b.facing = -1;
        m.hp = m.maxHp = BOSS8_HP;
        m.throwCd = 1.4f;
        m.seed = rndf(rngState, 0.0f, 6.28f);
        m.netId = ++netMonsterId;
        monsters.push_back(m);
        shake = std::max(shake, 0.45f);
        spawnSparkle(m.b.x + m.b.w * 0.5f, m.b.y + m.b.h * 0.5f, 30,
                     SDL_Color{255, 210, 120, 255});
        spawnSparkle(m.b.x + m.b.w * 0.5f, m.b.y + m.b.h * 0.5f, 18,
                     SDL_Color{190, 60, 60, 255});
    }
}

bool Game::checkRoofStages()
{
    if (levelIndex != 7 || state != ST_PLAY || netMode == NET_CLIENT)
        return false;

    // Этап 1: экзоскелет повержен, но дверь ещё закрыта. Как только Колян
    // собрал все пять бриллиантов, начинается сцена с маской.
    if (roofStage == 1) {
        if (!roofExoDead || roofMaskPlayed) return false;
        int total = 0, left = 0;
        for (const Jewel& jw : jewelry) {
            if (jw.type != 3) continue;
            ++total;
            if (!jw.taken) ++left;
        }
        if (total >= DIAMOND_DROPS && left == 0) {
            roofMaskPlayed = true;
            roofMaskThud = false;
            maskTimer = 0;
            player.vx = player.vy = 0;
            state = ST_MASK;
            return true;
        }
        return false;
    }

    // Этапы 2 и 3: когда последний браток падает, выходит следующая волна.
    if (roofStage == 2 || roofStage == 3) {
        bool any = false;
        for (const Monster& m : monsters)
            if (!m.dead) {
                any = true;
                break;
            }
        if (!any) beginRoofStage(roofStage + 1);
    }
    return false;
}

void Game::beginMaskSlide()
{
    // После снятой маски — короткий слайд прямо на арене. Он не грузит
    // новый уровень: по закрытию начинается вторая стадия боя.
    slideTexts.clear();
    slideTexts.push_back("ЧЕРТ, ЭТО ПРАВАЯ РУКА ЛЁХИ");
    slideIndex = 0;
    slideNextLevel = -1;
    slideWallScene = false;
    slideInLevel = true;
    slideResumeStage = 2;
    state = ST_SLIDE;
}

void Game::beginCaseCutscene()
{
    // После поднятого чемодана — полноэкранная сцена, как он открывается.
    // Игрок стоит на месте, таймер крутит анимацию.
    caseTimer = 0.0f;
    player.vx = player.vy = 0;
    state = ST_CASE;
}

void Game::beginCaseSlide()
{
    // Слайд после анимации чемодана. Бой уже закончен: по закрытию просто
    // возвращаемся на арену, где открыта дверь к выходу.
    slideTexts.clear();
    slideTexts.push_back("ПРИВЕТ ТЕБЕ ОТ БРАТВЫ, БРАТОК");
    slideIndex = 0;
    slideNextLevel = -1;
    slideWallScene = false;
    slideInLevel = true;
    slideResumeStage = 0;
    state = ST_SLIDE;
}

void Game::startGame()
{
    levelIndex = 0;
    kills = 0;
    score = 0;
    lives = START_LIVES;
    nextLifeScore = LIFE_BONUS_SCORE;
    deathTimer = 0;
    // Украшения каждый забег лежат по-новому.
    rngState ^= SDL_GetTicks();
    resetWorld(0);
    state = ST_PLAY;
}

} // namespace kolek
