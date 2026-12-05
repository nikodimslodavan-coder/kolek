#include "game/game.h"
#include "core/math.h"
#include "rendering/font.h"

namespace kolek {

void Game::drawWallpaper()
{
    // Второй уровень — технический этаж, у него свой бетонный фон.
    if (levelIndex == 1) {
        drawTechnicalWallpaper();
        return;
    }
    // Третий — вестибюль с мрамором и бронзой.
    if (levelIndex == 2) {
        drawLobbyWallpaper();
        return;
    }
    // Четвёртый — ночная парковка перед апартаментами.
    if (levelIndex == 3) {
        drawParkingWallpaper();
        return;
    }
    // Пятый — заброшенная лесопилка.
    if (levelIndex == 4) {
        drawSawmillWallpaper();
        return;
    }
    // Шестой — заброшенный вокзал с платформой и путями.
    if (levelIndex == 5) {
        drawStationWallpaper();
        return;
    }
    // Седьмой — заброшенный особняк с облупившимися обоями.
    if (levelIndex == 6) {
        drawMansionWallpaper();
        return;
    }
    // Восьмой — крыша особняка под ночным небом.
    if (levelIndex == 7) {
        drawRoofWallpaper();
        return;
    }

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Обои повторяются на каждом этаже высотой 272 px.
    for (float base = 0; base < lvl.h * TILE; base += 272.0f) {
        if (base + 272.0f < camY - 8.0f || base > camY + VIEW_H + 8.0f) continue;

        for (int tx = tx0; tx <= tx1; ++tx) {
            int band = ((tx / 24) % 7 + 7) % 7;
            SDL_Color baseCol = wallPalette[band];
            fillW(tx * 16.0f, base + 16.0f, 16.0f, 112.0f, baseCol);
            fillW(tx * 16.0f, base + 144.0f, 16.0f, 96.0f, shade(baseCol, 0.70f));

            // обои в тонкую полоску
            fillW(tx * 16.0f + 14.0f, base + 16.0f, 2.0f, 112.0f, shade(baseCol, 0.86f));
            fillW(tx * 16.0f + 14.0f, base + 144.0f, 2.0f, 96.0f, shade(baseCol, 0.60f));

            // панели-вагонка
            fillW(tx * 16.0f, base + 120.0f, 16.0f, 8.0f, SDL_Color{52, 34, 28, 255});
            fillW(tx * 16.0f, base + 232.0f, 16.0f, 8.0f, SDL_Color{44, 30, 26, 255});
            fillW(tx * 16.0f + 8.0f, base + 120.0f, 1.0f, 8.0f, SDL_Color{76, 52, 36, 255});
            fillW(tx * 16.0f + 8.0f, base + 232.0f, 1.0f, 8.0f, SDL_Color{66, 46, 32, 255});
        }

        // карнизы и плинтусы
        fillW(camX, base + 16.0f, static_cast<float>(VIEW_W), 3.0f, SDL_Color{70, 48, 34, 255});
        fillW(camX, base + 19.0f, static_cast<float>(VIEW_W), 1.0f, SDL_Color{112, 82, 50, 120});
        fillW(camX, base + 144.0f, static_cast<float>(VIEW_W), 3.0f, SDL_Color{58, 40, 30, 255});
        fillW(camX, base + 147.0f, static_cast<float>(VIEW_W), 1.0f, SDL_Color{94, 68, 44, 120});
        fillW(camX, base + 126.0f, static_cast<float>(VIEW_W), 2.0f, SDL_Color{36, 24, 22, 255});
        fillW(camX, base + 238.0f, static_cast<float>(VIEW_W), 2.0f, SDL_Color{30, 20, 18, 255});

        // мягкое затемнение у пола
        for (int i = 0; i < 6; ++i) {
            fillW(camX, base + 96.0f + i * 5.0f, static_cast<float>(VIEW_W), 5.0f,
                  SDL_Color{10, 6, 10, static_cast<Uint8>(6 + i * 3)});
            fillW(camX, base + 202.0f + i * 5.0f, static_cast<float>(VIEW_W), 5.0f,
                  SDL_Color{8, 5, 8, static_cast<Uint8>(10 + i * 4)});
        }
    }
}

void Game::drawTechnicalWallpaper()
{
    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Технический этаж: бетонные панели, кабельные лотки и аварийная
    // разметка. Полосы по 272 px совпадают с этажами карты.
    int band = 0;
    for (float base = 0; base < lvl.h * TILE; base += 272.0f, ++band) {
        if (base + 272.0f < camY - 8.0f || base > camY + VIEW_H + 8.0f) continue;

        for (int tx = tx0; tx <= tx1; ++tx) {
            // Цвет — на крупную панель шириной 4 тайла, а не на каждый тайл:
            // так стена читается как бетонные плиты, а не как шум.
            int block = tx / 4;
            uint32_t h = hash2(block, band * 37 + 11);
            int v = static_cast<int>(h % 14);

            // Холодный серо-зелёный бетон, низ панели темнее.
            SDL_Color panel{static_cast<Uint8>(42 + v), static_cast<Uint8>(48 + v),
                            static_cast<Uint8>(48 + v), 255};
            fillW(tx * 16.0f, base + 16.0f, 16.0f, 112.0f, panel);
            fillW(tx * 16.0f, base + 144.0f, 16.0f, 96.0f, shade(panel, 0.72f));

            // Вертикальные швы бетонных плит и заклёпки по углам.
            if (tx % 4 == 0) {
                fillW(tx * 16.0f, base + 16.0f, 1.0f, 224.0f,
                      SDL_Color{20, 24, 25, 255});
                fillW(tx * 16.0f + 1.0f, base + 16.0f, 1.0f, 224.0f,
                      SDL_Color{78, 86, 86, 90});
                fillW(tx * 16.0f + 3.0f, base + 22.0f, 2.0f, 2.0f,
                      SDL_Color{98, 104, 104, 190});
                fillW(tx * 16.0f + 3.0f, base + 138.0f, 2.0f, 2.0f,
                      SDL_Color{88, 94, 94, 160});
                fillW(tx * 16.0f + 3.0f, base + 150.0f, 2.0f, 2.0f,
                      SDL_Color{90, 96, 96, 160});
                fillW(tx * 16.0f + 3.0f, base + 230.0f, 2.0f, 2.0f,
                      SDL_Color{80, 86, 86, 150});
            }

            // Потёки и пятна на бетоне.
            if ((h >> 4) % 9 == 0)
                fillW(tx * 16.0f + 5.0f, base + 28.0f, 2.0f,
                      22.0f + static_cast<float>(h % 24),
                      SDL_Color{28, 26, 22, 70});
            if ((h >> 8) % 13 == 0)
                fillW(tx * 16.0f + 9.0f, base + 160.0f, 3.0f, 18.0f,
                      SDL_Color{20, 24, 22, 90});

            // Кабельный лоток под перекрытием.
            fillW(tx * 16.0f, base + 20.0f, 16.0f, 3.0f,
                  (tx % 3 == 1) ? SDL_Color{26, 28, 30, 255}
                                : SDL_Color{34, 36, 38, 255});
            fillW(tx * 16.0f, base + 20.0f, 16.0f, 1.0f,
                  SDL_Color{82, 88, 90, 255});
            if ((h >> 6) % 3 == 0)
                fillW(tx * 16.0f + 3.0f, base + 22.0f, 10.0f, 1.0f,
                      SDL_Color{98, 76, 50, 220});
        }

        // Горизонтальный шов между верхней и нижней плитой.
        fillW(camX, base + 143.0f, static_cast<float>(VIEW_W), 2.0f,
              SDL_Color{20, 24, 25, 255});
        fillW(camX, base + 145.0f, static_cast<float>(VIEW_W), 1.0f,
              SDL_Color{78, 86, 86, 80});

        // Аварийная разметка вдоль полов: жёлто-чёрная полоса на стене
        // прямо над перекрытием.
        const int row0 = static_cast<int>(base / TILE);
        for (int ty = row0; ty < row0 + 17; ++ty) {
            for (int tx = tx0; tx <= tx1; ++tx) {
                if (lvl.at(tx, ty) != '.') continue;
                char below = lvl.at(tx, ty + 1);
                if (below != '=' && below != '#') continue;
                float hy = ty * 16.0f + 10.0f;
                fillW(tx * 16.0f, hy, 16.0f, 6.0f,
                      SDL_Color{150, 112, 30, 255});
                for (int k = 0; k < 16; k += 6)
                    fillW(tx * 16.0f + k, hy, 3.0f, 6.0f,
                          SDL_Color{30, 28, 24, 255});
            }
        }

        // Пыльный низ стены и холодный отблеск под перекрытием.
        for (int i = 0; i < 5; ++i) {
            fillW(camX, base + 120.0f + i * 4.0f, static_cast<float>(VIEW_W),
                  4.0f, SDL_Color{10, 12, 12, static_cast<Uint8>(6 + i * 3)});
            fillW(camX, base + 236.0f + i * 7.0f, static_cast<float>(VIEW_W),
                  7.0f, SDL_Color{8, 10, 10, static_cast<Uint8>(8 + i * 4)});
        }
        fillW(camX, base + 16.0f, static_cast<float>(VIEW_W), 1.0f,
              SDL_Color{96, 104, 104, 90});
    }
}

void Game::drawLobbyWallpaper()
{
    // Вестибюль «ДАЙМОНДА»: светлый мрамор, бронзовые пилястры, дубовый
    // низ стены и ковровая дорожка. Пол основного зала — на шестом ряду
    // снизу; всё, что ниже, уходит в тёмную шахту пропастей.
    const float floorY = (lvl.h - 6) * TILE;
    const float wainTop = floorY - 74.0f;

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Тёмная шахта под полом: толща перекрытия, опоры и тусклый низ.
    fillW(camX - 8.0f, floorY, static_cast<float>(VIEW_W) + 16.0f,
          lvl.h * TILE - floorY, SDL_Color{14, 12, 16, 255});
    fillW(camX, floorY, static_cast<float>(VIEW_W), 6.0f,
          SDL_Color{56, 48, 40, 255});
    fillW(camX, floorY, static_cast<float>(VIEW_W), 1.0f,
          SDL_Color{118, 104, 84, 200});
    for (int tx = tx0; tx <= tx1; ++tx) {
        float x = tx * 16.0f;
        uint32_t h = hash2(tx, 31);
        // Кирпичная кладка дальней стены шахты.
        if (tx % 4 == 0) {
            fillW(x, floorY + 6.0f, 1.0f, lvl.h * TILE - floorY - 6.0f,
                  SDL_Color{8, 7, 9, 255});
            fillW(x + 1.0f, floorY + 6.0f, 1.0f, lvl.h * TILE - floorY - 6.0f,
                  SDL_Color{38, 32, 32, 90});
        }
        if ((h >> 4) % 7 == 0)
            fillW(x + 3.0f, floorY + 12.0f + static_cast<float>(h % 36), 2.0f,
                  12.0f, SDL_Color{30, 26, 28, 120});
        // Опорные пилоны, уходящие вниз.
        if (tx % 6 == 1) {
            fillW(x + 2.0f, floorY + 6.0f, 12.0f,
                  lvl.h * TILE - floorY - 6.0f, SDL_Color{22, 19, 22, 255});
            fillW(x + 3.0f, floorY + 6.0f, 2.0f,
                  lvl.h * TILE - floorY - 6.0f, SDL_Color{42, 36, 36, 255});
            fillW(x + 11.0f, floorY + 6.0f, 2.0f,
                  lvl.h * TILE - floorY - 6.0f, SDL_Color{10, 9, 11, 255});
        }
    }
    for (int i = 0; i < 4; ++i)
        fillW(camX, floorY + 26.0f + i * 14.0f, static_cast<float>(VIEW_W),
              12.0f, SDL_Color{34, 28, 28, static_cast<Uint8>(80 - i * 16)});
    fillW(camX + 40.0f, floorY + 74.0f, static_cast<float>(VIEW_W) - 80.0f,
          40.0f, SDL_Color{52, 40, 30, 45});

    // Потолок с кессонами и золочёным карнизом.
    fillW(camX, 0.0f, static_cast<float>(VIEW_W), 20.0f,
          SDL_Color{38, 30, 28, 255});
    for (int tx = tx0; tx <= tx1; ++tx) {
        if (tx % 2 != 0) continue;
        float x = tx * 16.0f;
        fillW(x + 2.0f, 3.0f, 12.0f, 11.0f, SDL_Color{26, 20, 20, 255});
        fillW(x + 3.0f, 4.0f, 10.0f, 1.0f, SDL_Color{58, 46, 38, 255});
    }
    fillW(camX, 20.0f, static_cast<float>(VIEW_W), 4.0f,
          SDL_Color{172, 140, 76, 255});
    fillW(camX, 24.0f, static_cast<float>(VIEW_W), 2.0f,
          SDL_Color{98, 78, 44, 255});
    fillW(camX, 26.0f, static_cast<float>(VIEW_W), 2.0f,
          SDL_Color{52, 40, 32, 255});

    // Стена по колоннам: мраморные панели, прожилки и дубовый низ.
    for (int tx = tx0; tx <= tx1; ++tx) {
        float x = tx * 16.0f;
        uint32_t h = hash2(tx / 2, 5);
        int v = static_cast<int>(h % 10);

        SDL_Color marble{static_cast<Uint8>(184 + v),
                         static_cast<Uint8>(174 + v),
                         static_cast<Uint8>(156 + v), 255};
        fillW(x, 28.0f, 16.0f, wainTop - 28.0f, marble);

        // Прожилки мрамора.
        if ((h >> 5) % 4 == 0) {
            fillW(x + 3.0f, 46.0f + static_cast<float>(h % 70), 1.0f,
                  16.0f + static_cast<float>(h % 22),
                  SDL_Color{158, 146, 126, 70});
            fillW(x + 9.0f, 108.0f + static_cast<float>(h % 34), 1.0f,
                  12.0f, SDL_Color{166, 154, 134, 55});
        }
        // Тёплый блик сверху панели.
        fillW(x, 28.0f, 16.0f, 2.0f, SDL_Color{216, 206, 186, 70});

        // Рамка панели каждые 5 тайлов.
        if (tx % 5 == 0) {
            fillW(x, 28.0f, 1.0f, wainTop - 28.0f,
                  SDL_Color{146, 132, 110, 120});
            fillW(x + 15.0f, 28.0f, 1.0f, wainTop - 28.0f,
                  SDL_Color{96, 84, 70, 90});
        }

        // Дубовая обшивка снизу, с филёнкой и золотым поясом.
        fillW(x, wainTop - 3.0f, 16.0f, 3.0f, SDL_Color{172, 140, 76, 255});
        fillW(x, wainTop, 16.0f, floorY - wainTop,
              SDL_Color{64, 43, 32, 255});
        fillW(x, wainTop, 16.0f, 1.0f, SDL_Color{96, 68, 46, 255});
        if (tx % 3 == 1)
            fillW(x + 3.0f, wainTop + 12.0f, 10.0f, floorY - wainTop - 20.0f,
                  SDL_Color{52, 35, 27, 255});
        fillW(x, floorY - 2.0f, 16.0f, 1.0f, SDL_Color{34, 23, 19, 255});

        // Бронзовая пилястра с капителью каждые 9 тайлов.
        if (tx % 9 == 3) {
            fillW(x + 1.0f, 26.0f, 14.0f, floorY - 26.0f,
                  SDL_Color{74, 54, 38, 255});
            fillW(x + 3.0f, 26.0f, 3.0f, floorY - 26.0f,
                  SDL_Color{108, 82, 54, 255});
            fillW(x + 10.0f, 26.0f, 3.0f, floorY - 26.0f,
                  SDL_Color{52, 38, 28, 255});
            fillW(x, 22.0f, 16.0f, 6.0f, SDL_Color{150, 118, 62, 255});
            fillW(x + 1.0f, 28.0f, 14.0f, 3.0f, SDL_Color{124, 96, 52, 255});
            fillW(x, floorY - 12.0f, 16.0f, 5.0f,
                  SDL_Color{132, 102, 56, 255});
        }
    }

    // Мягкий свет у пола и лёгкая пыль в воздухе.
    for (int i = 0; i < 4; ++i)
        fillW(camX, floorY - 26.0f + i * 6.0f, static_cast<float>(VIEW_W),
              6.0f, SDL_Color{255, 220, 160, static_cast<Uint8>(6 + i * 4)});
}

void Game::drawParkingWallpaper()
{
    // Ночная парковка перед «ДАЙМОНДОМ»: тёмное небо, фасад дома с
    // освещёнными окнами, асфальт с разметкой, фонари и джип у босса.
    const float floorY = (lvl.h - 2) * TILE;       // ряд 17 — асфальт
    const float asphaltTop = floorY - 42.0f;
    const float facadeTop = 62.0f;
    const float facadeBottom = asphaltTop - 6.0f;

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Небо: несколько холодных полос от почти чёрного к синему.
    for (int i = 0; i < 8; ++i) {
        SDL_Color sky{static_cast<Uint8>(10 + i * 3),
                      static_cast<Uint8>(14 + i * 4),
                      static_cast<Uint8>(34 + i * 5), 255};
        fillW(camX - 8.0f, static_cast<float>(i * 9), VIEW_W + 16.0f, 10.0f, sky);
    }

    // Редкие звёзды над крышей.
    for (int tx = tx0; tx <= tx1; ++tx) {
        for (int k = 0; k < 3; ++k) {
            uint32_t sh = hash2(tx * 3 + k, 29);
            if (sh % 6 != 0) continue;
            float starX = tx * 16.0f + static_cast<float>((sh >> 4) % 16);
            float starY = 3.0f + static_cast<float>((sh >> 9) % 52);
            Uint8 a = static_cast<Uint8>(90 + (sh >> 17) % 120);
            fillW(starX, starY, 1.0f, 1.0f, SDL_Color{210, 220, 255, a});
        }
    }

    // Луна с лёгким ореолом.
    {
        int mx = sx(386.0f);
        int my = sy(31.0f);
        fillCircle(mx, my, 10, SDL_Color{210, 214, 196, 26});
        fillCircle(mx, my, 8, SDL_Color{224, 224, 202, 235});
        fillCircle(mx - 2, my - 2, 6, SDL_Color{240, 238, 216, 245});
        fillCircle(mx + 3, my + 2, 2, SDL_Color{198, 198, 180, 150});
    }

    // Фасад апартаментов: тёмные бетонные панели и сетка окон.
    fillW(camX - 8.0f, facadeTop, VIEW_W + 16.0f,
          facadeBottom - facadeTop, SDL_Color{34, 37, 52, 255});
    // Парапет крыши.
    fillW(camX - 8.0f, facadeTop - 6.0f, VIEW_W + 16.0f, 7.0f,
          SDL_Color{24, 26, 38, 255});
    fillW(camX - 8.0f, facadeTop - 1.0f, VIEW_W + 16.0f, 2.0f,
          SDL_Color{76, 80, 100, 180});

    for (int tx = tx0; tx <= tx1; ++tx) {
        float x = tx * 16.0f;
        uint32_t h = hash2(tx, 13);

        // Вертикальные швы панелей и потёки.
        if (tx % 4 == 0) {
            fillW(x, facadeTop, 1.0f, facadeBottom - facadeTop,
                  SDL_Color{20, 22, 32, 255});
            fillW(x + 1.0f, facadeTop, 1.0f, facadeBottom - facadeTop,
                  SDL_Color{56, 60, 78, 70});
        }
        if ((h >> 5) % 11 == 0)
            fillW(x + 4.0f, facadeTop + 12.0f + static_cast<float>(h % 30),
                  2.0f, 26.0f + static_cast<float>((h >> 8) % 30),
                  SDL_Color{18, 20, 28, 80});

        // Четыре этажа окон. Часть горит тёплым светом, часть — тёмная.
        for (int row = 0; row < 4; ++row) {
            float wy = facadeTop + 14.0f + static_cast<float>(row) * 38.0f;
            uint32_t wh = hash2(tx, row * 41 + 7);
            bool lit = (wh % 7 < 3);
            bool curtain = ((wh >> 4) % 5 == 0);

            fillW(x + 2.0f, wy, 12.0f, 22.0f, SDL_Color{24, 26, 38, 255});
            SDL_Color glass = lit ? SDL_Color{232, 184, 94, 235}
                                  : SDL_Color{30, 40, 66, 220};
            if (curtain) glass = lit ? SDL_Color{198, 132, 78, 220}
                                     : SDL_Color{26, 32, 54, 220};
            fillW(x + 3.0f, wy + 1.0f, 10.0f, 20.0f, glass);

            // Переплёт и подоконник.
            fillW(x + 7.0f, wy + 1.0f, 1.0f, 20.0f,
                  SDL_Color{18, 20, 28, 200});
            fillW(x + 3.0f, wy + 10.0f, 10.0f, 1.0f,
                  SDL_Color{18, 20, 28, 180});
            fillW(x + 1.0f, wy + 21.0f, 14.0f, 2.0f,
                  SDL_Color{56, 58, 72, 220});
            if (lit)
                fillW(x + 4.0f, wy + 2.0f, 3.0f, 7.0f,
                      SDL_Color{255, 226, 160, 55});

            // Редкие балконы с решёткой.
            if ((wh >> 9) % 6 == 0) {
                fillW(x + 1.0f, wy + 23.0f, 14.0f, 2.0f,
                      SDL_Color{64, 66, 78, 255});
                for (int bx = 2; bx < 14; bx += 3)
                    fillW(x + static_cast<float>(bx), wy + 19.0f, 1.0f, 5.0f,
                          SDL_Color{52, 54, 66, 230});
            }
        }
    }

    // Цоколь и входная группа с тёплым светом.
    fillW(camX - 8.0f, facadeBottom - 22.0f, VIEW_W + 16.0f, 22.0f,
          SDL_Color{26, 27, 38, 255});
    fillW(camX - 8.0f, facadeBottom - 3.0f, VIEW_W + 16.0f, 3.0f,
          SDL_Color{52, 54, 66, 255});
    {
        const float doorX = 298.0f;
        const float doorTop = facadeBottom - 42.0f;
        fillW(doorX - 6.0f, doorTop - 4.0f, 60.0f, 46.0f,
              SDL_Color{20, 22, 32, 255});
        fillW(doorX, doorTop, 48.0f, 40.0f, SDL_Color{44, 42, 44, 255});
        fillW(doorX + 3.0f, doorTop + 4.0f, 18.0f, 33.0f,
              SDL_Color{232, 184, 96, 210});
        fillW(doorX + 27.0f, doorTop + 4.0f, 18.0f, 33.0f,
              SDL_Color{232, 184, 96, 210});
        fillW(doorX + 23.0f, doorTop + 4.0f, 2.0f, 33.0f,
              SDL_Color{28, 26, 30, 255});
        // Козырёк и табличка дома.
        fillW(doorX - 10.0f, doorTop - 8.0f, 68.0f, 5.0f,
              SDL_Color{76, 62, 44, 255});
        addLight(doorX + 24.0f, doorTop + 18.0f, 48.0f,
                 SDL_Color{255, 186, 96, 255}, 34.0f);
    }

    // Вывеска на фасаде.
    {
        const std::string sign = "АПАРТАМЕНТЫ «ДАЙМОНД»";
        int sw = pixfont::textWidth(sign, 1);
        float wx = 320.0f - sw * 0.5f;
        fillW(wx - 3.0f, facadeTop + 2.0f, static_cast<float>(sw) + 6.0f, 10.0f,
              SDL_Color{18, 19, 28, 230});
        pixfont::drawText(ren, sx(wx), sy(facadeTop + 3.0f), sign, 1,
                          SDL_Color{196, 176, 132, 220}, false);
    }

    // Тротуар и асфальт.
    fillW(camX - 8.0f, asphaltTop - 5.0f, VIEW_W + 16.0f, 6.0f,
          SDL_Color{66, 65, 68, 255});
    fillW(camX - 8.0f, asphaltTop - 5.0f, VIEW_W + 16.0f, 1.0f,
          SDL_Color{104, 102, 100, 180});
    fillW(camX - 8.0f, asphaltTop + 1.0f, VIEW_W + 16.0f,
          floorY - asphaltTop, SDL_Color{26, 27, 32, 255});

    // Разметка парковочных мест и мелкий мусор на асфальте.
    for (int tx = tx0; tx <= tx1; ++tx) {
        float x = tx * 16.0f;
        uint32_t h = hash2(tx, 61);
        if ((h >> 3) % 5 == 0)
            fillW(x + static_cast<float>(h % 12), asphaltTop + 8.0f +
                  static_cast<float>((h >> 8) % 24), 1.0f, 1.0f,
                  SDL_Color{56, 56, 62, 160});
    }
    for (float x = 24.0f; x < lvl.w * TILE; x += 64.0f) {
        fillW(x, floorY - 22.0f, 2.0f, 18.0f, SDL_Color{196, 194, 170, 80});
        fillW(x - 5.0f, floorY - 5.0f, 12.0f, 2.0f,
              SDL_Color{196, 194, 170, 55});
    }

    // Фонари: тёмные столбы с тёплыми лампами.
    auto lamp = [&](float lx, bool armRight) {
        float top = floorY - 118.0f;
        fillW(lx + 2.0f, top, 4.0f, floorY - top, SDL_Color{34, 35, 42, 255});
        fillW(lx + 2.0f, top, 1.0f, floorY - top, SDL_Color{66, 68, 78, 110});
        float armX = armRight ? lx + 4.0f : lx - 14.0f;
        fillW(armX, top, 16.0f, 3.0f, SDL_Color{34, 35, 42, 255});
        float headX = armRight ? lx + 16.0f : lx - 18.0f;
        fillW(headX, top - 2.0f, 8.0f, 5.0f, SDL_Color{28, 29, 36, 255});
        fillW(headX + 1.0f, top + 3.0f, 6.0f, 2.0f,
              SDL_Color{255, 214, 132, 245});
        addLight(headX + 4.0f, top + 7.0f, 66.0f,
                 SDL_Color{255, 198, 110, 255}, 58.0f);
        addLight(headX + 4.0f, floorY - 8.0f, 34.0f,
                 SDL_Color{255, 196, 108, 255}, 22.0f);
    };
    lamp(104.0f, true);
    lamp(548.0f, false);

    // Джип у босса — после победы он играет роль двери.
    {
        const float jx = JEEP_X;
        const float jy = floorY - 34.0f;

        fillW(jx, floorY - 3.0f, 78.0f, 3.0f, SDL_Color{0, 0, 0, 90});

        const SDL_Color body{58, 66, 50, 255};
        const SDL_Color bodyDark{38, 45, 34, 255};
        const SDL_Color bodyLight{86, 96, 70, 255};

        fillW(jx + 3.0f, jy + 14.0f, 66.0f, 16.0f, body);
        fillW(jx + 3.0f, jy + 14.0f, 66.0f, 2.0f, bodyLight);
        fillW(jx + 3.0f, jy + 28.0f, 66.0f, 3.0f, bodyDark);
        fillW(jx + 2.0f, jy + 10.0f, 22.0f, 7.0f, body);
        fillW(jx + 2.0f, jy + 10.0f, 22.0f, 1.0f, bodyLight);
        fillW(jx + 26.0f, jy + 3.0f, 30.0f, 14.0f, body);
        fillW(jx + 54.0f, jy + 9.0f, 16.0f, 8.0f, body);
        fillW(jx + 26.0f, jy + 3.0f, 30.0f, 2.0f, bodyLight);

        // Стёкла и стойки кузова.
        fillW(jx + 30.0f, jy + 5.0f, 11.0f, 9.0f, SDL_Color{78, 104, 116, 255});
        fillW(jx + 44.0f, jy + 5.0f, 8.0f, 9.0f, SDL_Color{70, 94, 106, 255});
        fillW(jx + 41.0f, jy + 3.0f, 2.0f, 14.0f, bodyDark);
        fillW(jx + 31.0f, jy + 6.0f, 3.0f, 3.0f, SDL_Color{132, 158, 166, 140});

        // Колёса.
        for (float wx : {jx + 8.0f, jx + 52.0f}) {
            fillW(wx, jy + 26.0f, 14.0f, 14.0f, SDL_Color{22, 22, 25, 255});
            fillW(wx + 3.0f, jy + 29.0f, 8.0f, 8.0f, SDL_Color{48, 49, 52, 255});
            fillW(wx + 5.0f, jy + 31.0f, 4.0f, 4.0f, SDL_Color{92, 94, 96, 255});
        }

        // Фары, бампер и запасное колесо сзади.
        fillW(jx + 66.0f, jy + 14.0f, 3.0f, 4.0f, SDL_Color{255, 230, 150, 245});
        fillW(jx + 67.0f, jy + 15.0f, 2.0f, 2.0f, SDL_Color{255, 248, 210, 255});
        fillW(jx + 2.0f, jy + 24.0f, 68.0f, 3.0f, SDL_Color{30, 31, 34, 255});
        fillW(jx - 1.0f, jy + 13.0f, 6.0f, 12.0f, SDL_Color{24, 25, 27, 255});
        fillW(jx, jy + 15.0f, 4.0f, 8.0f, SDL_Color{46, 48, 44, 255});
        addLight(jx + 68.0f, jy + 16.0f, 30.0f,
                 SDL_Color{255, 210, 130, 255}, 30.0f);
        if (bossDefeated) {
            float pulse = 0.5f + 0.5f * std::sin(timeSec * 4.0f);
            addLight(jx + JEEP_W * 0.5f, jy + 12.0f, 86.0f,
                     SDL_Color{255, 214, 130, 255}, 48.0f + 38.0f * pulse);
        }
    }
}

void Game::drawSawmillWallpaper()
{
    // Заброшенная лесопилка: ночной лес за проломами в дощатой стене,
    // ржавые пилы, штабели брёвен, конвейер и пыль в лунном свете.
    const float floorY = (lvl.h - 2) * TILE;   // ряд 20 — дощатый пол
    const float wallTop = 20.0f;
    const float windowTop = 52.0f;
    const float windowBottom = 158.0f;

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Ночное небо и далёкий лес: они видны сквозь проломы в стене.
    for (int i = 0; i < 12; ++i) {
        SDL_Color sky{static_cast<Uint8>(8 + i * 2),
                      static_cast<Uint8>(14 + i * 3),
                      static_cast<Uint8>(26 + i * 3), 255};
        fillW(camX - 8.0f, i * floorY / 12.0f, VIEW_W + 16.0f,
              floorY / 12.0f + 1.0f, sky);
    }

    // Луна и редкие звёзды над крышей.
    fillCircle(sx(96.0f), sy(40.0f), 12, SDL_Color{206, 214, 196, 24});
    fillCircle(sx(96.0f), sy(40.0f), 7, SDL_Color{222, 226, 204, 220});
    fillCircle(sx(94.0f), sy(38.0f), 5, SDL_Color{240, 238, 216, 235});
    for (int tx = tx0; tx <= tx1; ++tx) {
        for (int k = 0; k < 2; ++k) {
            uint32_t sh = hash2(tx * 5 + k, 47);
            if (sh % 7 != 0) continue;
            fillW(tx * 16.0f + static_cast<float>((sh >> 3) % 16),
                  8.0f + static_cast<float>((sh >> 8) % 58), 1.0f, 1.0f,
                  SDL_Color{208, 218, 244,
                            static_cast<Uint8>(80 + (sh >> 15) % 120)});
        }
    }

    // Силуэты сосен за стеной.
    for (int tx = tx0; tx <= tx1; ++tx) {
        uint32_t th = hash2(tx, 73);
        if ((th >> 4) % 3 != 0) continue;
        float treeX = tx * 16.0f + static_cast<float>(th % 12);
        float treeH = 54.0f + static_cast<float>((th >> 7) % 74);
        float baseY = windowBottom + 8.0f;
        fillW(treeX + 7.0f, baseY - treeH, 2.0f, treeH,
              SDL_Color{12, 20, 20, 255});
        fillTriangle(sx(treeX), sy(baseY - treeH * 0.42f),
                     sx(treeX + 16.0f), sy(baseY - treeH * 0.42f),
                     sx(treeX + 8.0f), sy(baseY - treeH),
                     SDL_Color{14, 28, 24, 255});
        fillTriangle(sx(treeX + 1.0f), sy(baseY - treeH * 0.18f),
                     sx(treeX + 15.0f), sy(baseY - treeH * 0.18f),
                     sx(treeX + 8.0f), sy(baseY - treeH * 0.62f),
                     SDL_Color{13, 25, 22, 255});
    }

    // Дощатая стена с проломами: доски, щели и следы гнили.
    auto windowAt = [](int tx) {
        int m = ((tx % 36) + 36) % 36;
        return m >= 10 && m <= 17;
    };
    for (int tx = tx0; tx <= tx1; ++tx) {
        float x = tx * 16.0f;
        uint32_t h = hash2(tx, 91);
        if (windowAt(tx)) {
            // Рама пролома и осколки стекла.
            fillW(x, windowTop, 16.0f, 5.0f, SDL_Color{38, 27, 19, 255});
            fillW(x, windowBottom, 16.0f, 6.0f, SDL_Color{34, 24, 17, 255});
            if (tx % 36 == 10)
                fillW(x, windowTop, 3.0f, windowBottom - windowTop + 6.0f,
                      SDL_Color{30, 21, 15, 255});
            if (tx % 36 == 17)
                fillW(x + 13.0f, windowTop, 3.0f,
                      windowBottom - windowTop + 6.0f,
                      SDL_Color{30, 21, 15, 255});
            if ((h >> 5) % 4 == 0) {
                fillTriangle(sx(x + 4.0f), sy(windowBottom - 1.0f),
                             sx(x + 9.0f), sy(windowBottom - 1.0f),
                             sx(x + 7.0f), sy(windowBottom - 18.0f),
                             SDL_Color{96, 120, 124, 120});
            }
            continue;
        }

        int v = static_cast<int>(h % 10);
        SDL_Color plank{static_cast<Uint8>(52 + v),
                        static_cast<Uint8>(38 + v / 2),
                        static_cast<Uint8>(27 + v / 3), 255};
        fillW(x, wallTop, 16.0f, floorY - wallTop, plank);
        // Вертикальный стык досок и светлая кромка.
        fillW(x + 15.0f, wallTop, 1.0f, floorY - wallTop,
              SDL_Color{24, 17, 13, 255});
        fillW(x, wallTop, 16.0f, 1.0f, SDL_Color{82, 60, 40, 90});

        // Горизонтальные стыки, сучки и потёки.
        if ((h >> 4) % 5 == 0)
            fillW(x, 76.0f + static_cast<float>(h % 70), 16.0f, 1.0f,
                  SDL_Color{28, 20, 15, 190});
        if ((h >> 9) % 7 == 0)
            fillCircle(sx(x + 4.0f + static_cast<float>(h % 8)),
                       sy(40.0f + static_cast<float>((h >> 6) % 120)),
                       1, SDL_Color{26, 18, 13, 200});
        if ((h >> 12) % 11 == 0)
            fillW(x + 5.0f, 120.0f + static_cast<float>(h % 60), 2.0f,
                  16.0f, SDL_Color{24, 18, 14, 90});
        // Дыры, сквозь которые тоже проглядывает лес.
        if ((h >> 17) % 23 == 0)
            fillW(x + 4.0f, 96.0f + static_cast<float>(h % 80), 6.0f, 11.0f,
                  SDL_Color{12, 20, 20, 255});
    }

    // Силовые балки и стойки каркаса.
    fillW(camX - 8.0f, wallTop, VIEW_W + 16.0f, 5.0f,
          SDL_Color{38, 27, 18, 255});
    fillW(camX - 8.0f, wallTop, VIEW_W + 16.0f, 1.0f,
          SDL_Color{92, 66, 42, 120});
    fillW(camX - 8.0f, windowBottom + 6.0f, VIEW_W + 16.0f, 4.0f,
          SDL_Color{34, 24, 16, 220});
    for (int tx = tx0; tx <= tx1; ++tx) {
        if (tx % 12 != 3) continue;
        float x = tx * 16.0f;
        fillW(x, wallTop, 6.0f, floorY - wallTop, SDL_Color{35, 25, 17, 255});
        fillW(x + 1.0f, wallTop, 2.0f, floorY - wallTop,
              SDL_Color{66, 46, 30, 255});
        fillW(x + 5.0f, wallTop, 1.0f, floorY - wallTop,
              SDL_Color{20, 14, 10, 255});
    }

    // Крыша: тёмные металлические листы и свисающие цепи.
    fillW(camX - 8.0f, 0.0f, VIEW_W + 16.0f, 16.0f,
          SDL_Color{17, 17, 20, 255});
    for (int tx = tx0; tx <= tx1; ++tx) {
        fillW(tx * 16.0f, 0.0f, 1.0f, 16.0f, SDL_Color{32, 33, 37, 255});
        if (tx % 7 == 2)
            fillW(tx * 16.0f, 0.0f, 16.0f, 3.0f, SDL_Color{42, 43, 47, 255});
    }
    for (int tx = tx0; tx <= tx1; ++tx) {
        uint32_t ch = hash2(tx, 113);
        if ((ch >> 4) % 9 != 0) continue;
        float cx = tx * 16.0f + 8.0f;
        float len = 22.0f + static_cast<float>((ch >> 8) % 70);
        SDL_SetRenderDrawColor(ren, 40, 40, 42, 210);
        SDL_RenderDrawLine(ren, sx(cx), sy(15.0f), sx(cx), sy(15.0f + len));
        for (float ly = 18.0f; ly < 15.0f + len; ly += 7.0f) {
            SDL_SetRenderDrawColor(ren, 52, 52, 54, 220);
            SDL_Rect link{static_cast<int>(sx(cx)) - 1,
                          static_cast<int>(sy(ly)), 3, 4};
            SDL_RenderDrawRect(ren, &link);
        }
    }

    // Ржавая дисковая пила — главный силуэт цеха.
    auto blade = [&](float bx, float by, float radius) {
        int cx = sx(bx);
        int cy = sy(by);
        int ir = static_cast<int>(radius);
        fillCircle(cx, cy, ir, SDL_Color{46, 48, 48, 255});
        fillCircle(cx, cy, ir - 3, SDL_Color{78, 80, 76, 255});
        fillCircle(cx, cy, ir - 10, SDL_Color{104, 106, 98, 255});
        for (int i = 0; i < 16; ++i) {
            float a = static_cast<float>(i) * 6.2831853f / 16.0f;
            float a2 = a + 0.11f;
            fillTriangle(cx + static_cast<int>(std::cos(a) * (ir - 2)),
                         cy + static_cast<int>(std::sin(a) * (ir - 2)),
                         cx + static_cast<int>(std::cos(a2) * (ir - 2)),
                         cy + static_cast<int>(std::sin(a2) * (ir - 2)),
                         cx + static_cast<int>(std::cos(a + 0.055f) *
                                              (ir + 7)),
                         cy + static_cast<int>(std::sin(a + 0.055f) *
                                              (ir + 7)),
                         SDL_Color{58, 60, 58, 255});
        }
        fillCircle(cx, cy, 7, SDL_Color{132, 82, 46, 255});
        fillCircle(cx, cy, 4, SDL_Color{62, 44, 32, 255});
        SDL_SetRenderDrawColor(ren, 116, 72, 40, 150);
        SDL_RenderDrawLine(ren, cx - ir + 8, cy + 6, cx + ir - 12, cy + 14);
        SDL_RenderDrawLine(ren, cx - 6, cy - ir + 10, cx + 8, cy + ir - 12);
    };
    // Нижний цех: две большие пилы под перекрытием второго этажа.
    blade(712.0f, floorY - 58.0f, 42.0f);
    blade(1304.0f, floorY - 62.0f, 36.0f);
    addLight(712.0f, floorY - 58.0f, 78.0f,
             SDL_Color{255, 196, 118, 255}, 22.0f);
    // Верхний настил: пила поменьше над лестницей.
    blade(520.0f, 112.0f, 26.0f);
    addLight(520.0f, 112.0f, 54.0f, SDL_Color{255, 196, 118, 255}, 16.0f);

    // Штабель брёвен слева и ржавый конвейер справа.
    auto logPile = [&](float px, float py) {
        for (int row = 0; row < 3; ++row) {
            for (int i = 0; i < 4 - row; ++i) {
                float lx = px + i * 26.0f + row * 13.0f;
                float ly = py - row * 17.0f;
                fillW(lx, ly, 25.0f, 15.0f, SDL_Color{62, 43, 28, 255});
                fillW(lx, ly, 25.0f, 3.0f, SDL_Color{92, 66, 42, 255});
                SDL_SetRenderDrawColor(ren, 40, 28, 18, 255);
                SDL_Rect cut{static_cast<int>(sx(lx + 20.0f)),
                             static_cast<int>(sy(ly + 1.0f)), 5, 13};
                SDL_RenderFillRect(ren, &cut);
                fillCircle(sx(lx + 22.0f), sy(ly + 7.0f), 3,
                           SDL_Color{142, 106, 66, 255});
                fillCircle(sx(lx + 22.0f), sy(ly + 7.0f), 1,
                           SDL_Color{92, 64, 38, 255});
            }
        }
    };
    logPile(238.0f, floorY - 18.0f);
    logPile(1178.0f, floorY - 52.0f);

    {
        float cx = 986.0f;
        float cy = floorY - 30.0f;
        fillW(cx, cy, 190.0f, 9.0f, SDL_Color{62, 46, 34, 255});
        fillW(cx, cy, 190.0f, 2.0f, SDL_Color{96, 70, 44, 255});
        fillW(cx, cy + 9.0f, 190.0f, 4.0f, SDL_Color{36, 28, 22, 255});
        for (int i = 0; i < 8; ++i) {
            float rx = cx + 8.0f + i * 23.0f;
            fillCircle(sx(rx), sy(cy + 5.0f), 4, SDL_Color{48, 50, 50, 255});
            fillCircle(sx(rx), sy(cy + 5.0f), 1, SDL_Color{130, 88, 54, 255});
        }
        SDL_SetRenderDrawColor(ren, 86, 62, 40, 220);
        SDL_RenderDrawLine(ren, sx(cx + 6.0f), sy(cy - 8.0f),
                           sx(cx + 184.0f), sy(cy - 20.0f));
        SDL_RenderDrawLine(ren, sx(cx + 6.0f), sy(cy - 8.0f),
                           sx(cx + 12.0f), sy(cy + 8.0f));
    }

    // Лампа над пилой и пыль в лунном свете.
    fillW(636.0f, 18.0f, 2.0f, 34.0f, SDL_Color{32, 32, 34, 255});
    fillTriangle(sx(622.0f), sy(52.0f), sx(652.0f), sy(52.0f),
                 sx(637.0f), sy(63.0f), SDL_Color{58, 48, 34, 255});
    fillW(634.0f, 62.0f, 6.0f, 3.0f, SDL_Color{255, 210, 132, 235});
    addLight(637.0f, 66.0f, 90.0f, SDL_Color{255, 190, 112, 255}, 46.0f);

    for (int tx = tx0; tx <= tx1; ++tx) {
        uint32_t dh = hash2(tx, 131);
        if ((dh >> 5) % 4 != 0) continue;
        for (int k = 0; k < 3; ++k) {
            float dx = tx * 16.0f + static_cast<float>((dh >> (k * 3)) % 16);
            float dy = 48.0f + static_cast<float>((dh >> (k * 5 + 2)) % 150);
            fillW(dx, dy, 1.0f, 1.0f,
                  SDL_Color{255, 228, 170,
                            static_cast<Uint8>(30 + (dh >> 9) % 50)});
        }
    }

    // Земля под полом и древесная труха у стен.
    fillW(camX - 8.0f, floorY, VIEW_W + 16.0f, lvl.h * TILE - floorY,
          SDL_Color{18, 15, 14, 255});
    fillW(camX - 8.0f, floorY - 4.0f, VIEW_W + 16.0f, 4.0f,
          SDL_Color{38, 30, 22, 220});
    for (int tx = tx0; tx <= tx1; ++tx) {
        uint32_t sh = hash2(tx, 151);
        if ((sh >> 4) % 3 != 0) continue;
        float sx0 = tx * 16.0f + static_cast<float>(sh % 13);
        fillW(sx0, floorY - 4.0f, 3.0f + static_cast<float>(sh % 4), 1.0f,
              SDL_Color{112, 90, 60, 180});
    }
}

// ---------------------------------------------------------------------------
//  Тайлы
// ---------------------------------------------------------------------------
void Game::drawStationWallpaper()
{
    // Заброшенный вокзал: верхний зал с высокими арочными окнами и нижний
    // тоннель, куда спускаются пути. Штукатурка облупилась, лампы давно
    // погасли, но луна всё ещё пробивается сквозь битые стёкла.
    const float platformY = 9 * TILE;
    const float railY = 19 * TILE;
    const float totalH = lvl.h * TILE;

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Верхний зал: тёплая пыльная штукатурка, темнеющая к потолку.
    const int upperBands = 10;
    for (int i = 0; i < upperBands; ++i) {
        int v = i * 4;
        SDL_Color wall{static_cast<Uint8>(42 + v),
                       static_cast<Uint8>(36 + v * 3 / 4),
                       static_cast<Uint8>(30 + v / 2), 255};
        fillW(camX - 8.0f, platformY * i / upperBands, VIEW_W + 16.0f,
              platformY / upperBands + 1.0f, wall);
    }

    // Нижний тоннель: холодный камень, уходящий в темноту.
    const float lowerH = totalH - platformY;
    const int lowerBands = 12;
    for (int i = 0; i < lowerBands; ++i) {
        int v = i * 2;
        SDL_Color wall{static_cast<Uint8>(32 - v / 2),
                       static_cast<Uint8>(30 - v / 2),
                       static_cast<Uint8>(30 - v / 2), 255};
        fillW(camX - 8.0f, platformY + lowerH * i / lowerBands,
              VIEW_W + 16.0f, lowerH / lowerBands + 1.0f, wall);
    }

    // Кирпичные полосы и потёки на верхней стене.
    for (int by = 16; by < static_cast<int>(platformY); by += 16) {
        SDL_Color seam = (by < 64) ? SDL_Color{30, 25, 22, 180}
                                   : SDL_Color{46, 38, 31, 150};
        fillW(camX - 8.0f, static_cast<float>(by), VIEW_W + 16.0f, 1.0f, seam);
    }
    for (int tx = tx0; tx <= tx1; ++tx) {
        if (tx % 11 != 3) continue;
        uint32_t h = hash2(tx, 2);
        SDL_Color stain{34, 29, 24, static_cast<Uint8>(70 + h % 50)};
        fillW(tx * 16.0f + static_cast<float>(h % 7), 18.0f,
              3.0f, platformY - 24.0f, stain);
    }

    // Высокие арочные окна с луной и звёздами.
    for (int wx = 6; wx < lvl.w - 4; wx += 16) {
        float x = wx * 16.0f;
        if (x + 48.0f < camX - 24.0f || x > camX + VIEW_W + 24.0f) continue;
        const float wy = 42.0f;
        const float ww = 34.0f;
        const float wh = 88.0f;
        const float cx = x + ww * 0.5f;

        // Рама и ночная синева за стеклом.
        fillCircle(sx(cx), sy(wy + ww * 0.5f), 21,
                   SDL_Color{58, 48, 38, 255});
        fillW(x - 3.0f, wy + ww * 0.5f, ww + 6.0f, wh, SDL_Color{58, 48, 38, 255});
        fillCircle(sx(cx), sy(wy + ww * 0.5f), 17,
                   SDL_Color{16, 24, 42, 255});
        fillW(x + 1.0f, wy + ww * 0.5f, ww - 2.0f, wh - 4.0f,
              SDL_Color{16, 24, 42, 255});

        // Луна и редкие звёзды.
        if (wx % 48 == 6) {
            fillCircle(sx(x + 12.0f), sy(wy + 18.0f), 8,
                       SDL_Color{196, 205, 190, 34});
            fillCircle(sx(x + 12.0f), sy(wy + 18.0f), 5,
                       SDL_Color{214, 218, 198, 230});
        }
        uint32_t h = hash2(wx, 7);
        for (int s = 0; s < 3; ++s) {
            int stx = static_cast<int>(x + 5 + (h >> (s * 5)) % 24);
            int sty = static_cast<int>(wy + 24 + (h >> (s * 3 + 2)) % 52);
            fillW(static_cast<float>(stx), static_cast<float>(sty), 1.0f, 1.0f,
                  SDL_Color{190, 200, 188, 150});
        }

        // Переплёт и треснувшее стекло.
        fillW(cx - 1.0f, wy + ww * 0.5f, 2.0f, wh, SDL_Color{54, 44, 35, 255});
        fillW(x + 1.0f, wy + 58.0f, ww - 2.0f, 2.0f,
              SDL_Color{54, 44, 35, 255});
        if ((wx / 16) % 3 == 1) {
            SDL_SetRenderDrawColor(ren, 150, 164, 158, 90);
            SDL_RenderDrawLine(ren, sx(x + 6.0f), sy(wy + 34.0f),
                               sx(x + 21.0f), sy(wy + 62.0f));
            SDL_RenderDrawLine(ren, sx(x + 21.0f), sy(wy + 62.0f),
                               sx(x + 17.0f), sy(wy + 84.0f));
        }

        // Облупившаяся штукатурка у подоконника.
        fillW(x - 4.0f, wy + wh + 2.0f, ww + 8.0f, 4.0f,
              SDL_Color{54, 44, 35, 255});
        fillW(x - 5.0f, wy + wh + 6.0f, ww + 10.0f, 2.0f,
              SDL_Color{30, 26, 24, 200});
    }

    // Висячие лампы под потолком — почти все разбиты.
    for (int lx = 11; lx < lvl.w - 2; lx += 15) {
        float x = lx * 16.0f;
        if (x + 20.0f < camX - 20.0f || x > camX + VIEW_W + 20.0f) continue;
        fillW(x + 7.0f, 16.0f, 1.0f, 40.0f, SDL_Color{26, 22, 20, 255});
        fillTriangle(sx(x + 2.0f), sy(56.0f), sx(x + 13.0f), sy(56.0f),
                     sx(x + 7.0f), sy(66.0f), SDL_Color{50, 44, 34, 255});
        bool lit = (lx % 3 == 2);
        fillCircle(sx(x + 7.0f), sy(68.0f), lit ? 9 : 5,
                   lit ? SDL_Color{232, 188, 92, 26}
                       : SDL_Color{60, 52, 40, 120});
        fillCircle(sx(x + 7.0f), sy(68.0f), lit ? 3 : 2,
                   lit ? SDL_Color{255, 226, 148, 220}
                       : SDL_Color{72, 62, 48, 180});
    }

    // Таблички с названием станции.
    for (int bx = 20; bx < lvl.w - 20; bx += 33) {
        float x = bx * 16.0f;
        if (x + 80.0f < camX - 20.0f || x > camX + VIEW_W + 20.0f) continue;
        fillW(x - 2.0f, 17.0f, 76.0f, 18.0f, SDL_Color{22, 34, 28, 255});
        fillW(x, 19.0f, 72.0f, 14.0f, SDL_Color{36, 58, 48, 255});
        fillW(x, 19.0f, 72.0f, 1.0f, SDL_Color{134, 148, 118, 150});
        pixfont::drawTextCentered(ren, sx(x + 36.0f), sy(23.0f), "ВОКЗАЛ", 1,
                                  SDL_Color{206, 198, 168, 220}, false);
    }

    // Нижний тоннель: опоры и кирпичная кладка.
    for (int by = static_cast<int>(platformY); by < static_cast<int>(totalH); by += 12) {
        fillW(camX - 8.0f, static_cast<float>(by), VIEW_W + 16.0f, 1.0f,
              SDL_Color{18, 17, 18, 130});
    }
    for (int px = 3; px < lvl.w; px += 13) {
        float x = px * 16.0f;
        if (x + 20.0f < camX - 20.0f || x > camX + VIEW_W + 20.0f) continue;
        fillW(x, platformY, 12.0f, railY - platformY,
              SDL_Color{40, 36, 34, 255});
        fillW(x, platformY, 12.0f, 5.0f, SDL_Color{54, 48, 43, 255});
        fillW(x + 2.0f, platformY + 5.0f, 8.0f, railY - platformY - 10.0f,
              SDL_Color{34, 31, 30, 255});
        if (px % 26 == 3) {
            fillW(x + 4.0f, platformY + 26.0f, 4.0f, 6.0f,
                  SDL_Color{26, 24, 22, 255});
            fillCircle(sx(x + 6.0f), sy(platformY + 32.0f), 10,
                       SDL_Color{220, 160, 72, 18});
            fillCircle(sx(x + 6.0f), sy(platformY + 32.0f), 3,
                       SDL_Color{244, 202, 120, 190});
        }
    }

    // Дальняя арка тоннеля в глубине путей.
    for (int ax = 9; ax < lvl.w; ax += 26) {
        float x = ax * 16.0f;
        if (x + 60.0f < camX - 20.0f || x > camX + VIEW_W + 20.0f) continue;
        fillW(x, railY - 62.0f, 52.0f, 60.0f, SDL_Color{14, 12, 14, 255});
        fillCircle(sx(x + 26.0f), sy(railY - 62.0f), 26,
                   SDL_Color{14, 12, 14, 255});
        SDL_SetRenderDrawColor(ren, 52, 46, 40, 160);
        for (int k = 0; k <= 4; ++k) {
            SDL_RenderDrawLine(ren, sx(x), sy(railY - 54.0f + k * 12.0f),
                               sx(x + 52.0f), sy(railY - 54.0f + k * 12.0f));
        }
    }
}

void Game::drawMansionWallpaper()
{
    // Заброшенный особняк: пять этажей и крыша. Тёмные обои в полоску,
    // облупившаяся штукатурка, дубовая обшивка у пола, паутина по углам
    // и пыль в лунном свете.
    const float totalH = lvl.h * TILE;
    const float bottomFloorY =
        MANSION_FLOOR_ROWS[MANSION_FLOOR_COUNT - 1] * TILE;

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Под нижним этажом — тёмный подвал с опорами.
    fillW(camX - 8.0f, bottomFloorY, VIEW_W + 16.0f, totalH - bottomFloorY,
          SDL_Color{14, 11, 12, 255});
    for (int tx = tx0; tx <= tx1; ++tx) {
        if (tx % 7 != 2) continue;
        float x = tx * 16.0f;
        fillW(x + 4.0f, bottomFloorY + 6.0f, 8.0f,
              totalH - bottomFloorY - 6.0f, SDL_Color{20, 16, 16, 255});
        fillW(x + 4.0f, bottomFloorY + 6.0f, 2.0f,
              totalH - bottomFloorY - 6.0f, SDL_Color{32, 25, 22, 255});
    }

    // Обои на каждом этаже: полосы, ромбы и облупившиеся куски штукатурки.
    auto room = [&](float top, float bottom) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            float x = tx * 16.0f;
            uint32_t h = hash2(tx, 211);
            int v = static_cast<int>(h % 9);
            SDL_Color paper{static_cast<Uint8>(52 + v),
                            static_cast<Uint8>(35 + v / 2),
                            static_cast<Uint8>(38 + v / 3), 255};
            fillW(x, top, 16.0f, bottom - top, paper);

            // Тонкая полоска и золотистый блик обоев.
            fillW(x + 2.0f, top, 2.0f, bottom - top, shade(paper, 0.78f));
            fillW(x + 13.0f, top, 1.0f, bottom - top,
                  SDL_Color{118, 92, 64, 45});

            // Ромбовидный рисунок обоев.
            for (float my = top + 20.0f; my < bottom - 8.0f; my += 30.0f) {
                float mx = x + 8.0f;
                SDL_Color motif{112, 84, 54, 70};
                fillTriangle(sx(mx), sy(my - 4.0f), sx(mx + 4.0f), sy(my),
                             sx(mx), sy(my + 4.0f), motif);
                fillTriangle(sx(mx), sy(my - 4.0f), sx(mx - 4.0f), sy(my),
                             sx(mx), sy(my + 4.0f), motif);
                fillW(mx - 1.0f, my - 1.0f, 2.0f, 2.0f,
                      SDL_Color{146, 112, 70, 60});
            }

            // Потёки и тёмные пятна.
            if ((h >> 4) % 5 == 0) {
                float py = top + 8.0f +
                           static_cast<float>((h >> 8) %
                                              static_cast<int>(bottom - top - 26));
                fillW(x + 3.0f + static_cast<float>(h % 9), py, 1.0f, 18.0f,
                      SDL_Color{28, 22, 22, 120});
            }

            // Облупившаяся штукатурка: светлое пятно и полосы дранки.
            if ((h >> 7) % 11 == 0) {
                float py = top + 20.0f +
                           static_cast<float>((h >> 12) %
                                              static_cast<int>(bottom - top - 44));
                fillW(x + 2.0f, py, 12.0f, 18.0f, SDL_Color{72, 62, 50, 230});
                fillW(x + 4.0f, py + 3.0f, 8.0f, 1.0f,
                      SDL_Color{46, 38, 30, 210});
                fillW(x + 3.0f, py + 8.0f, 10.0f, 1.0f,
                      SDL_Color{46, 38, 30, 210});
                fillW(x + 5.0f, py + 13.0f, 6.0f, 1.0f,
                      SDL_Color{52, 42, 34, 210});
                fillTriangle(sx(x + 2.0f), sy(py), sx(x + 8.0f), sy(py),
                             sx(x + 2.0f), sy(py + 5.0f),
                             SDL_Color{60, 50, 40, 220});
            }
        }
    };

    // Дубовая обшивка снизу и золотой карниз над ней.
    auto wainscot = [&](float floorY) {
        const float top = floorY - 60.0f;
        fillW(camX - 8.0f, top - 3.0f, VIEW_W + 16.0f, 3.0f,
              SDL_Color{132, 100, 56, 255});
        fillW(camX - 8.0f, top, VIEW_W + 16.0f, 60.0f,
              SDL_Color{48, 33, 25, 255});
        for (int tx = tx0; tx <= tx1; ++tx) {
            float x = tx * 16.0f;
            if (tx % 4 == 0) {
                fillW(x, top, 1.0f, 60.0f, SDL_Color{28, 19, 15, 255});
                fillW(x + 1.0f, top, 1.0f, 60.0f,
                      SDL_Color{78, 54, 38, 120});
            }
            if (tx % 4 == 2) {
                fillW(x + 3.0f, top + 9.0f, 10.0f, 42.0f,
                      SDL_Color{39, 26, 20, 255});
                fillW(x + 3.0f, top + 9.0f, 10.0f, 1.0f,
                      SDL_Color{68, 46, 32, 220});
            }
        }
        fillW(camX - 8.0f, floorY - 4.0f, VIEW_W + 16.0f, 4.0f,
              SDL_Color{26, 17, 14, 255});
    };

    for (int fi = 0; fi < MANSION_FLOOR_COUNT; ++fi) {
        const float floorY = MANSION_FLOOR_ROWS[fi] * TILE;
        const float top = (fi == 0)
                              ? 16.0f
                              : MANSION_FLOOR_ROWS[fi - 1] * TILE + 16.0f;
        room(top, floorY);
        wainscot(floorY);

        // Карниз у потолка каждой комнаты.
        fillW(camX - 8.0f, top, VIEW_W + 16.0f, 4.0f,
              SDL_Color{124, 94, 54, 255});
        fillW(camX - 8.0f, top + 4.0f, VIEW_W + 16.0f, 2.0f,
              SDL_Color{54, 39, 30, 255});
    }

    // Паутина в углах каждой комнаты: несколько лучей и поперечных нитей.
    for (int fi = 0; fi < MANSION_FLOOR_COUNT; ++fi) {
        const float top = (fi == 0)
                              ? 16.0f
                              : MANSION_FLOOR_ROWS[fi - 1] * TILE + 16.0f;
        for (int tx = tx0; tx <= tx1; ++tx) {
            if ((tx + fi * 3) % 17 != 5) continue;
            float x = tx * 16.0f;
            SDL_SetRenderDrawColor(ren, 196, 196, 184, 55);
            for (int k = 1; k <= 4; ++k) {
                SDL_RenderDrawLine(ren, sx(x + 1.0f), sy(top + 1.0f),
                                   sx(x + 7.0f * k), sy(top + 4.0f * k));
            }
            for (int k = 1; k <= 3; ++k) {
                SDL_RenderDrawLine(ren, sx(x + 4.0f), sy(top + 2.0f + k * 3.0f),
                                   sx(x + 22.0f), sy(top + 2.0f + k * 2.0f));
            }
            SDL_RenderDrawLine(ren, sx(x + 2.0f), sy(top + 2.0f),
                               sx(x + 18.0f), sy(top + 18.0f));
        }
    }

    // Трещины на стене и пыль, подсвеченная луной.
    for (int fi = 0; fi < MANSION_FLOOR_COUNT; ++fi) {
        const float floorY = MANSION_FLOOR_ROWS[fi] * TILE;
        const float top = (fi == 0)
                              ? 16.0f
                              : MANSION_FLOOR_ROWS[fi - 1] * TILE + 16.0f;
        for (int tx = tx0; tx <= tx1; ++tx) {
            uint32_t h = hash2(tx, 241 + fi * 17);
            if ((h >> 5) % 13 == 0) {
                float x = tx * 16.0f + 4.0f;
                float y = top + 8.0f +
                          static_cast<float>((h >> 9) %
                                             static_cast<int>(floorY - top - 24));
                SDL_SetRenderDrawColor(ren, 30, 25, 24, 150);
                SDL_RenderDrawLine(ren, sx(x), sy(y), sx(x + 3.0f), sy(y + 6.0f));
                SDL_RenderDrawLine(ren, sx(x + 3.0f), sy(y + 6.0f),
                                   sx(x + 1.0f), sy(y + 13.0f));
            }
            if ((h >> 11) % 5 == 0) {
                float dx = tx * 16.0f + static_cast<float>(h % 16);
                float dy = top + 12.0f +
                           static_cast<float>((h >> 7) %
                                              static_cast<int>(floorY - top - 20));
                fillW(dx, dy, 1.0f, 1.0f,
                      SDL_Color{232, 220, 190,
                                static_cast<Uint8>(24 + (h >> 15) % 40)});
            }
        }
    }
}

void Game::drawRoofWallpaper()
{
    // Ночное небо над крышей особняка: холодный градиент, луна, звёзды,
    // далёкий город и силуэты крыш. Всё, что ниже линии крыши, закроют
    // тайлы самого уровня.
    for (int i = 0; i < 17; ++i) {
        float t = static_cast<float>(i) / 16.0f;
        SDL_Color sky{static_cast<Uint8>(7 + 16 * t),
                      static_cast<Uint8>(9 + 21 * t),
                      static_cast<Uint8>(28 + 34 * t), 255};
        SDL_Rect r{0, i * 16, VIEW_W, 16};
        SDL_SetRenderDrawColor(ren, sky.r, sky.g, sky.b, 255);
        SDL_RenderFillRect(ren, &r);
    }

    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);

    // Звёзды: редкие точки с лёгким мерцанием.
    for (int tx = tx0; tx <= tx1; ++tx) {
        for (int k = 0; k < 3; ++k) {
            uint32_t h = hash2(tx * 3 + k, 73);
            if (h % 4 != 0) continue;
            float x = tx * 16.0f + static_cast<float>(h % 16);
            float y = (1 + static_cast<int>((h >> 4) % 12)) * 16.0f +
                      static_cast<float>((h >> 8) % 16);
            Uint8 a = static_cast<Uint8>(110 + (h >> 12) % 120);
            fillW(x, y, 1.0f, 1.0f, SDL_Color{225, 228, 240, a});
            if ((h >> 16) % 7 == 0)
                fillW(x - 1.0f, y, 3.0f, 1.0f,
                      SDL_Color{190, 200, 230, static_cast<Uint8>(a / 2)});
        }
    }

    // Луна с мягким ореолом и кратерами.
    int mx = sx(32 * 16.0f);
    int my = sy(2 * 16.0f);
    if (mx > -60 && mx < VIEW_W + 60) {
        for (int r = 27; r > 20; --r)
            fillCircle(mx, my, r, SDL_Color{200, 210, 235, 18});
        fillCircle(mx, my, 20, SDL_Color{226, 224, 206, 255});
        fillCircle(mx, my, 18, SDL_Color{244, 242, 226, 255});
        fillCircle(mx - 6, my - 4, 4, SDL_Color{210, 208, 190, 255});
        fillCircle(mx + 5, my + 6, 3, SDL_Color{212, 210, 194, 255});
        fillCircle(mx + 8, my - 8, 2, SDL_Color{214, 212, 196, 255});
        fillCircle(mx - 3, my + 10, 2, SDL_Color{216, 214, 198, 255});
    }

    // Далёкий город: силуэты домов с редкими жёлтыми окнами.
    for (int bx = tx0 / 2 * 2; bx <= tx1; bx += 2) {
        uint32_t h = hash2(bx / 2, 97);
        int bh = 14 + static_cast<int>(h % 30);
        float wx = bx * 16.0f;
        fillW(wx, 272.0f - bh, 32.0f, static_cast<float>(bh),
              SDL_Color{12, 14, 26, 255});
        fillW(wx, 272.0f - bh, 32.0f, 2.0f, SDL_Color{24, 28, 48, 255});
        for (int wy = 0; wy < 4; ++wy) {
            for (int wxo = 0; wxo < 3; ++wxo) {
                uint32_t wh = hash2(bx + wxo, 131 + wy);
                if (wh % 5 != 0) continue;
                float px = wx + 4.0f + wxo * 10.0f;
                float py = 272.0f - bh + 5.0f + wy * 7.0f;
                if (py + 2.0f > 270.0f) continue;
                fillW(px, py, 2.0f, 2.0f,
                      SDL_Color{214, 186, 104,
                                static_cast<Uint8>(150 + (wh >> 8) % 90)});
            }
        }
    }

    // Водонапорная башня слева.
    {
        float tx = 11 * 16.0f;
        SDL_Color dark{16, 18, 32, 255};
        SDL_Color rim{54, 60, 88, 255};
        fillW(tx + 5.0f, 220.0f, 3.0f, 52.0f, dark);
        fillW(tx + 22.0f, 220.0f, 3.0f, 52.0f, dark);
        fillW(tx + 5.0f, 238.0f, 20.0f, 2.0f, dark);
        fillW(tx + 8.0f, 228.0f, 14.0f, 2.0f, dark);
        fillW(tx + 2.0f, 190.0f, 28.0f, 30.0f, dark);
        fillW(tx + 2.0f, 190.0f, 28.0f, 2.0f, rim);
        fillW(tx + 2.0f, 216.0f, 28.0f, 2.0f, rim);
        fillTriangle(sx(tx), sy(190.0f), sx(tx + 30.0f), sy(190.0f),
                     sx(tx + 15.0f), sy(180.0f), dark);
        fillW(tx + 13.0f, 178.0f, 4.0f, 3.0f, rim);
    }

    // Антенна справа с мигающим красным огоньком.
    {
        float ax = 66 * 16.0f + 8.0f;
        fillW(ax, 182.0f, 1.0f, 90.0f, SDL_Color{18, 20, 34, 255});
        fillW(ax - 10.0f, 202.0f, 21.0f, 1.0f,
              SDL_Color{22, 24, 40, 255});
        fillW(ax - 6.0f, 192.0f, 13.0f, 1.0f,
              SDL_Color{22, 24, 40, 255});
        float blink = 0.5f + 0.5f * std::sin(timeSec * 3.0f);
        fillCircle(sx(ax), sy(180.0f), 2,
                   SDL_Color{224, 62, 62, static_cast<Uint8>(110 + 120 * blink)});
    }
}

void Game::drawTiles()
{
    int tx0 = std::max(0, static_cast<int>(camX / TILE) - 1);
    int tx1 = std::min(lvl.w - 1, static_cast<int>((camX + VIEW_W) / TILE) + 1);
    for (int ty = 0; ty < lvl.h; ++ty) {
        int y = sy(ty * 16.0f);
        if (y <= -20 || y >= VIEW_H + 20) continue;
        for (int tx = tx0; tx <= tx1; ++tx) {
            int x = sx(tx * 16.0f);
            switch (lvl.at(tx, ty)) {
                case '#': drawBrick(x, y, tx, ty); break;
                case '=': drawFloorTile(x, y, tx, ty); break;
                case 't': drawTableTile(x, y, tx, ty); break;
                case 'u': drawStumpTile(x, y, tx, ty); break;
                case 'S': drawStepTile(x, y, tx, ty); break;
                case 'L': drawLadder(x, y); break;
                case '.': drawPitTile(x, y, tx, ty); break;
                default: break;
            }
        }
    }
}

void Game::drawBrick(int x, int y, int tx, int ty)
{
    if (levelIndex == 1) {
        // Технический этаж: серый бетонный блок с тёмным швом.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 10);
        SDL_Color bbase{static_cast<Uint8>(60 + bv), static_cast<Uint8>(64 + bv),
                        static_cast<Uint8>(64 + bv), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 38, 42, 42, 255);
        SDL_RenderDrawLine(ren, x, y + 7, x + 15, y + 7);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        int boff = (ty % 2 == 0) ? 8 : 0;
        SDL_RenderDrawLine(ren, x + boff, y, x + boff, y + 6);
        SDL_SetRenderDrawColor(ren, bbase.r + 20, bbase.g + 20, bbase.b + 18, 80);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        return;
    }

    if (levelIndex == 2) {
        // Вестибюль: светлые мраморные блоки с тонкими швами.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 8);
        SDL_Color bbase{static_cast<Uint8>(152 + bv),
                        static_cast<Uint8>(144 + bv),
                        static_cast<Uint8>(126 + bv), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 118, 108, 92, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        if ((bh >> 3) % 3 == 0) {
            SDL_SetRenderDrawColor(ren, 132, 122, 104, 200);
            SDL_RenderDrawLine(ren, x + 2, y + 4 + static_cast<int>(bh % 6),
                               x + 10, y + 9 + static_cast<int>(bh % 4));
        }
        SDL_SetRenderDrawColor(ren, 196, 188, 168, 90);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        return;
    }

    if (levelIndex == 3) {
        // Парковка: тёмные бетонные блоки ограды.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 8);
        SDL_Color bbase{static_cast<Uint8>(34 + bv),
                        static_cast<Uint8>(36 + bv),
                        static_cast<Uint8>(46 + bv), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 20, 22, 30, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        int boff = (ty % 2 == 0) ? 8 : 0;
        SDL_RenderDrawLine(ren, x + boff, y, x + boff, y + 7);
        SDL_SetRenderDrawColor(ren, bbase.r + 24, bbase.g + 24, bbase.b + 26, 70);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        return;
    }

    if (levelIndex == 4) {
        // Лесопилка: тёмные доски с мхом и ржавыми гвоздями.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 10);
        SDL_Color bbase{static_cast<Uint8>(46 + bv),
                        static_cast<Uint8>(35 + bv / 2),
                        static_cast<Uint8>(26 + bv / 3), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 24, 17, 12, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, bbase.r + 24, bbase.g + 20, bbase.b + 12, 80);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        if ((bh >> 5) % 5 == 0) {
            SDL_SetRenderDrawColor(ren, 52, 72, 40, 140);
            SDL_Rect moss{x + 2, y + 9 + static_cast<int>(bh % 4), 7, 3};
            SDL_RenderFillRect(ren, &moss);
        }
        if ((bh >> 9) % 3 == 0)
            fillCircle(x + 4 + static_cast<int>(bh % 8),
                       y + 4 + static_cast<int>((bh >> 3) % 8), 1,
                       SDL_Color{28, 22, 16, 220});
        return;
    }

    if (levelIndex == 5) {
        // Вокзал: старый кафель цвета выцветшей зелени с потёками копоти.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 9);
        SDL_Color bbase{static_cast<Uint8>(70 + bv / 3),
                        static_cast<Uint8>(78 + bv / 2),
                        static_cast<Uint8>(66 + bv / 3), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 44, 48, 40, 255);
        SDL_RenderDrawLine(ren, x, y + 11, x + 15, y + 11);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, 106, 112, 94, 80);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        if ((bh >> 5) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 34, 36, 30, 160);
            SDL_Rect grime{x + 2 + static_cast<int>(bh % 8), y + 3, 4, 7};
            SDL_RenderFillRect(ren, &grime);
        }
        if ((bh >> 9) % 5 == 0) {
            SDL_SetRenderDrawColor(ren, 92, 96, 78, 90);
            SDL_Rect sp{x + 3, y + 6 + static_cast<int>(bh % 5), 6, 1};
            SDL_RenderFillRect(ren, &sp);
        }
        return;
    }

    if (levelIndex == 6) {
        // Особняк: тёмные дубовые панели с потёртой позолотой.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 10);
        SDL_Color bbase{static_cast<Uint8>(48 + bv / 2),
                        static_cast<Uint8>(35 + bv / 3),
                        static_cast<Uint8>(29 + bv / 3), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 26, 18, 15, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, bbase.r + 26, bbase.g + 18, bbase.b + 12, 90);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        // Тонкая золотая жилка и следы гнили.
        if ((bh >> 4) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 132, 102, 56, 90);
            SDL_Rect gilt{x + 1, y + 5 + static_cast<int>(bh % 6), 14, 1};
            SDL_RenderFillRect(ren, &gilt);
        }
        if ((bh >> 8) % 7 == 0) {
            SDL_SetRenderDrawColor(ren, 24, 20, 17, 180);
            SDL_Rect damp{x + 2 + static_cast<int>(bh % 9), y + 4, 3, 8};
            SDL_RenderFillRect(ren, &damp);
        }
        return;
    }

    if (levelIndex == 7) {
        // Крыша: тёмный кирпич парапета, подсвеченный луной.
        uint32_t bh = hash2(tx, ty);
        int bv = static_cast<int>(bh % 8);
        SDL_Color bbase{static_cast<Uint8>(42 + bv),
                        static_cast<Uint8>(40 + bv / 2),
                        static_cast<Uint8>(52 + bv / 2), 255};
        SDL_SetRenderDrawColor(ren, bbase.r, bbase.g, bbase.b, 255);
        SDL_Rect br{x, y, 16, 16};
        SDL_RenderFillRect(ren, &br);
        SDL_SetRenderDrawColor(ren, 20, 22, 34, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        int boff = (ty % 2 == 0) ? 8 : 0;
        SDL_RenderDrawLine(ren, x + boff, y, x + boff, y + 7);
        SDL_RenderDrawLine(ren, x + (boff == 8 ? 0 : 8), y + 8,
                           x + (boff == 8 ? 0 : 8), y + 15);
        SDL_SetRenderDrawColor(ren, 92, 100, 136, 80);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        if ((bh >> 4) % 5 == 0) {
            SDL_SetRenderDrawColor(ren, 26, 30, 40, 160);
            SDL_Rect damp{x + 2 + static_cast<int>(bh % 9), y + 5, 4, 7};
            SDL_RenderFillRect(ren, &damp);
        }
        return;
    }

    uint32_t h = hash2(tx, ty);
    int v = static_cast<int>(h % 12);
    SDL_Color base{static_cast<Uint8>(58 + v), static_cast<Uint8>(39 + v / 2),
                   static_cast<Uint8>(43 + v / 3), 255};
    SDL_SetRenderDrawColor(ren, base.r, base.g, base.b, 255);
    SDL_Rect r{x, y, 16, 16};
    SDL_RenderFillRect(ren, &r);

    SDL_SetRenderDrawColor(ren, 36, 24, 29, 255);
    SDL_RenderDrawLine(ren, x, y + 7, x + 15, y + 7);
    SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
    int off = (ty % 2 == 0) ? 8 : 0;
    SDL_RenderDrawLine(ren, x + off, y, x + off, y + 6);
    SDL_RenderDrawLine(ren, x + (off == 8 ? 0 : 8), y + 8, x + (off == 8 ? 0 : 8), y + 14);

    SDL_SetRenderDrawColor(ren, base.r + 18, base.g + 12, base.b + 10, 90);
    SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
}

void Game::drawFloorTile(int x, int y, int tx, int ty)
{
    (void)tx;
    if (levelIndex == 1) {
        // Технический этаж: стальной настил с поперечными рёбрами.
        SDL_SetRenderDrawColor(ren, 58, 62, 64, 255);
        SDL_Rect fr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &fr);
        SDL_SetRenderDrawColor(ren, 92, 98, 100, 255);
        SDL_Rect ftop{x, y, 16, 4};
        SDL_RenderFillRect(ren, &ftop);
        SDL_SetRenderDrawColor(ren, 128, 134, 136, 255);
        SDL_Rect fshine{x, y, 16, 1};
        SDL_RenderFillRect(ren, &fshine);
        SDL_SetRenderDrawColor(ren, 40, 44, 46, 255);
        int foff = (ty % 2 == 0) ? 4 : 12;
        SDL_RenderDrawLine(ren, x + foff, y + 4, x + foff, y + 15);
        SDL_SetRenderDrawColor(ren, 22, 26, 28, 160);
        SDL_Rect fbottom{x, y + 13, 16, 3};
        SDL_RenderFillRect(ren, &fbottom);
        return;
    }

    if (levelIndex == 2) {
        // Вестибюль: полированный мрамор в шахматку.
        bool darkTile = ((tx / 2 + ty) % 2 == 0);
        SDL_Color ftile = darkTile ? SDL_Color{76, 68, 60, 255}
                                   : SDL_Color{112, 102, 88, 255};
        SDL_SetRenderDrawColor(ren, ftile.r, ftile.g, ftile.b, 255);
        SDL_Rect fr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &fr);
        SDL_SetRenderDrawColor(ren, 46, 40, 36, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, 148, 138, 120, 90);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        if ((hash2(tx, ty) >> 4) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 94, 86, 74, 140);
            SDL_RenderDrawLine(ren, x + 3, y + 4, x + 8, y + 10);
        }
        return;
    }

    if (levelIndex == 3) {
        // Парковка: тёмный асфальт с белой разметкой.
        uint32_t fh = hash2(tx, ty);
        int fv = static_cast<int>(fh % 8);
        SDL_Color abase{static_cast<Uint8>(40 + fv),
                        static_cast<Uint8>(40 + fv),
                        static_cast<Uint8>(46 + fv), 255};
        SDL_SetRenderDrawColor(ren, abase.r, abase.g, abase.b, 255);
        SDL_Rect fr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &fr);
        SDL_SetRenderDrawColor(ren, 68, 68, 76, 200);
        SDL_Rect atop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &atop);
        SDL_SetRenderDrawColor(ren, 88, 88, 94, 90);
        SDL_Rect aline{x, y, 16, 1};
        SDL_RenderFillRect(ren, &aline);
        if ((fh >> 4) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 26, 26, 30, 140);
            SDL_Rect spot{x + 3 + static_cast<int>(fh % 6), y + 5,
                          3, 2};
            SDL_RenderFillRect(ren, &spot);
        }
        if (tx % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 196, 194, 170, 120);
            SDL_Rect mark{x + 7, y + 4, 2, 12};
            SDL_RenderFillRect(ren, &mark);
        }
        return;
    }

    if (levelIndex == 4) {
        // Лесопилка: широкие доски пола, стыки и древесная труха.
        uint32_t fh = hash2(tx, ty);
        int fv = static_cast<int>(fh % 8);
        SDL_Color fbase{static_cast<Uint8>(54 + fv),
                        static_cast<Uint8>(41 + fv / 2),
                        static_cast<Uint8>(29 + fv / 3), 255};
        SDL_SetRenderDrawColor(ren, fbase.r, fbase.g, fbase.b, 255);
        SDL_Rect fr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &fr);
        SDL_SetRenderDrawColor(ren, 26, 19, 14, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, fbase.r + 28, fbase.g + 20, fbase.b + 12, 90);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        if ((fh >> 5) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 30, 22, 15, 200);
            SDL_Rect seam{x + 4 + static_cast<int>(fh % 7), y + 5, 1, 10};
            SDL_RenderFillRect(ren, &seam);
        }
        if ((fh >> 9) % 5 == 0) {
            SDL_SetRenderDrawColor(ren, 128, 104, 70, 150);
            SDL_Rect sp{x + 2 + static_cast<int>(fh % 10), y + 9, 3, 1};
            SDL_RenderFillRect(ren, &sp);
        }
        return;
    }

    if (levelIndex == 5) {
        uint32_t fh = hash2(tx, ty);
        if (ty < 15) {
            // Верхняя платформа: бетонные плиты и жёлтая предупредительная
            // полоса вдоль края.
            int fv = static_cast<int>(fh % 9);
            SDL_SetRenderDrawColor(ren, 104 + fv, 98 + fv / 2, 86 + fv / 3, 255);
            SDL_Rect pr{x, y, 16, 16};
            SDL_RenderFillRect(ren, &pr);
            SDL_SetRenderDrawColor(ren, 142, 134, 116, 255);
            SDL_Rect ptop{x, y, 16, 3};
            SDL_RenderFillRect(ren, &ptop);
            SDL_SetRenderDrawColor(ren, 196, 158, 52, 220);
            SDL_Rect pstripe{x, y + 3, 16, 2};
            SDL_RenderFillRect(ren, &pstripe);
            SDL_SetRenderDrawColor(ren, 62, 56, 48, 255);
            SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
            SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
            if ((fh >> 4) % 5 == 0) {
                SDL_SetRenderDrawColor(ren, 74, 66, 56, 180);
                SDL_RenderDrawLine(ren, x + 2, y + 7 + static_cast<int>(fh % 5),
                                   x + 9, y + 10 + static_cast<int>(fh % 3));
            }
        } else {
            // Нижние пути: балласт, шпалы и две стальные нитки рельсов.
            int fv = static_cast<int>(fh % 10);
            SDL_SetRenderDrawColor(ren, 50 + fv, 49 + fv, 48 + fv / 2, 255);
            SDL_Rect pr{x, y, 16, 16};
            SDL_RenderFillRect(ren, &pr);
            SDL_SetRenderDrawColor(ren, 72, 70, 66, 180);
            for (int g = 0; g < 5; ++g) {
                int gx = static_cast<int>(x + (fh >> (g * 4)) % 14);
                int gy = y + 2 + static_cast<int>((fh >> (g * 3 + 1)) % 12);
                SDL_Rect gravel{gx, gy, 2, 1};
                SDL_RenderFillRect(ren, &gravel);
            }
            // Шпалы.
            for (int sx0 = 0; sx0 < 16; sx0 += 8) {
                SDL_SetRenderDrawColor(ren, 58, 42, 30, 255);
                SDL_Rect tie{x + sx0 + 1, y + 3, 3, 11};
                SDL_RenderFillRect(ren, &tie);
            }
            // Рельсы.
            SDL_SetRenderDrawColor(ren, 126, 128, 130, 255);
            SDL_Rect rail1{x, y + 4, 16, 2};
            SDL_Rect rail2{x, y + 11, 16, 2};
            SDL_RenderFillRect(ren, &rail1);
            SDL_RenderFillRect(ren, &rail2);
            SDL_SetRenderDrawColor(ren, 190, 192, 190, 120);
            SDL_Rect shine1{x, y + 4, 16, 1};
            SDL_Rect shine2{x, y + 11, 16, 1};
            SDL_RenderFillRect(ren, &shine1);
            SDL_RenderFillRect(ren, &shine2);
            SDL_SetRenderDrawColor(ren, 38, 32, 28, 255);
            SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        }
        return;
    }

    if (levelIndex == 6) {
        // Особняк: наборный паркет из тёмного дуба с потёртостями.
        uint32_t fh = hash2(tx, ty);
        bool darkTile = ((tx / 2 + ty) % 2 == 0);
        SDL_Color fbase = darkTile ? SDL_Color{66, 45, 31, 255}
                                   : SDL_Color{76, 53, 36, 255};
        SDL_SetRenderDrawColor(ren, fbase.r, fbase.g, fbase.b, 255);
        SDL_Rect fr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &fr);
        SDL_SetRenderDrawColor(ren, 36, 24, 17, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, fbase.r + 24, fbase.g + 16, fbase.b + 10, 80);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        // Доски паркета и мелкие царапины.
        SDL_SetRenderDrawColor(ren, 44, 30, 21, 180);
        SDL_RenderDrawLine(ren, x + 4, y + 4, x + 4, y + 11);
        SDL_RenderDrawLine(ren, x + 10, y + 4, x + 10, y + 11);
        if ((fh >> 5) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 94, 68, 46, 140);
            SDL_Rect scratch{x + 2 + static_cast<int>(fh % 9), y + 8, 4, 1};
            SDL_RenderFillRect(ren, &scratch);
        }
        return;
    }

    if (levelIndex == 7) {
        // Крыша: тёмная черепица, подсвеченная луной.
        uint32_t fh = hash2(tx, ty);
        bool darkTile = ((tx / 2 + ty) % 2 == 0);
        SDL_Color fbase = darkTile ? SDL_Color{54, 58, 76, 255}
                                   : SDL_Color{64, 68, 88, 255};
        SDL_SetRenderDrawColor(ren, fbase.r, fbase.g, fbase.b, 255);
        SDL_Rect fr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &fr);
        SDL_SetRenderDrawColor(ren, 26, 28, 42, 255);
        SDL_RenderDrawLine(ren, x, y + 15, x + 15, y + 15);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, fbase.r + 34, fbase.g + 36,
                               fbase.b + 38, 90);
        SDL_RenderDrawLine(ren, x + 1, y + 1, x + 14, y + 1);
        SDL_SetRenderDrawColor(ren, 38, 40, 56, 180);
        SDL_RenderDrawLine(ren, x + 4, y + 4, x + 4, y + 11);
        SDL_RenderDrawLine(ren, x + 10, y + 4, x + 10, y + 11);
        if ((fh >> 5) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 82, 88, 112, 130);
            SDL_Rect scratch{x + 2 + static_cast<int>(fh % 9), y + 8, 4, 1};
            SDL_RenderFillRect(ren, &scratch);
        }
        return;
    }

    SDL_SetRenderDrawColor(ren, 62, 40, 29, 255);
    SDL_Rect r{x, y, 16, 16};
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, 112, 74, 44, 255);
    SDL_Rect top{x, y, 16, 4};
    SDL_RenderFillRect(ren, &top);
    SDL_SetRenderDrawColor(ren, 146, 100, 58, 255);
    SDL_Rect shine{x, y, 16, 1};
    SDL_RenderFillRect(ren, &shine);

    SDL_SetRenderDrawColor(ren, 44, 28, 22, 255);
    int off = (ty % 2 == 0) ? 4 : 12;
    SDL_RenderDrawLine(ren, x + off, y + 4, x + off, y + 15);
    SDL_SetRenderDrawColor(ren, 24, 16, 14, 150);
    SDL_Rect bottom{x, y + 13, 16, 3};
    SDL_RenderFillRect(ren, &bottom);
}

void Game::drawTableTile(int x, int y, int tx, int ty)
{
    if (levelIndex == 1) {
        // Технический этаж: вместо стола — тяжёлый металлический ящик.
        SDL_SetRenderDrawColor(ren, 62, 66, 62, 255);
        SDL_Rect cr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &cr);
        if (lvl.at(tx, ty - 1) != 't') {
            SDL_SetRenderDrawColor(ren, 104, 108, 96, 255);
            SDL_Rect ctop{x, y, 16, 5};
            SDL_RenderFillRect(ren, &ctop);
            SDL_SetRenderDrawColor(ren, 138, 142, 126, 255);
            SDL_Rect cline{x, y, 16, 1};
            SDL_RenderFillRect(ren, &cline);
        }
        if (lvl.at(tx, ty + 1) != 't') {
            SDL_SetRenderDrawColor(ren, 40, 44, 42, 255);
            SDL_Rect cshadow{x, y + 13, 16, 3};
            SDL_RenderFillRect(ren, &cshadow);
            SDL_SetRenderDrawColor(ren, 48, 52, 48, 255);
            SDL_Rect clegL{x + 2, y + 5, 3, 11};
            SDL_Rect clegR{x + 11, y + 5, 3, 11};
            SDL_RenderFillRect(ren, &clegL);
            SDL_RenderFillRect(ren, &clegR);
        }
        SDL_SetRenderDrawColor(ren, 82, 86, 80, 160);
        SDL_Rect crib{x + 3, y + 8, 10, 1};
        SDL_RenderFillRect(ren, &crib);
        SDL_SetRenderDrawColor(ren, 152, 156, 140, 140);
        for (int i = 0; i < 2; ++i) {
            SDL_Rect rivet{x + 3 + i * 9, y + 11, 1, 1};
            SDL_RenderFillRect(ren, &rivet);
        }
        return;
    }

    if (levelIndex == 2) {
        // Вестибюль: стойка ресепшена из тёмного дуба с латунной кромкой.
        SDL_SetRenderDrawColor(ren, 62, 40, 28, 255);
        SDL_Rect cr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &cr);
        if (lvl.at(tx, ty - 1) != 't') {
            SDL_SetRenderDrawColor(ren, 128, 96, 54, 255);
            SDL_Rect ctop{x, y, 16, 5};
            SDL_RenderFillRect(ren, &ctop);
            SDL_SetRenderDrawColor(ren, 178, 142, 78, 255);
            SDL_Rect cline{x, y, 16, 1};
            SDL_RenderFillRect(ren, &cline);
            SDL_SetRenderDrawColor(ren, 84, 58, 36, 255);
            SDL_Rect cedg{x, y + 5, 16, 1};
            SDL_RenderFillRect(ren, &cedg);
        }
        if (lvl.at(tx, ty + 1) != 't') {
            SDL_SetRenderDrawColor(ren, 40, 26, 20, 255);
            SDL_Rect cshadow{x, y + 13, 16, 3};
            SDL_RenderFillRect(ren, &cshadow);
            SDL_SetRenderDrawColor(ren, 48, 32, 22, 255);
            SDL_Rect clegL{x + 2, y + 6, 3, 10};
            SDL_Rect clegR{x + 11, y + 6, 3, 10};
            SDL_RenderFillRect(ren, &clegL);
            SDL_RenderFillRect(ren, &clegR);
        }
        SDL_SetRenderDrawColor(ren, 148, 116, 64, 120);
        SDL_Rect crib{x + 3, y + 9, 10, 1};
        SDL_RenderFillRect(ren, &crib);
        fillCircle(x + 8, y + 8, 1, SDL_Color{190, 150, 84, 255});
        return;
    }

    if (levelIndex == 3) {
        // Парковка: тяжёлый бетонный блок с жёлто-чёрной полосой.
        uint32_t ch = hash2(tx, ty);
        int cv = static_cast<int>(ch % 8);
        SDL_Color cbase{static_cast<Uint8>(92 + cv),
                        static_cast<Uint8>(90 + cv),
                        static_cast<Uint8>(84 + cv), 255};
        SDL_SetRenderDrawColor(ren, cbase.r, cbase.g, cbase.b, 255);
        SDL_Rect cr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &cr);

        // Верхняя кромка блока и нижняя тень.
        if (lvl.at(tx, ty - 1) != 't') {
            SDL_SetRenderDrawColor(ren, 142, 138, 128, 255);
            SDL_Rect ctop{x, y, 16, 5};
            SDL_RenderFillRect(ren, &ctop);
            SDL_SetRenderDrawColor(ren, 176, 172, 158, 255);
            SDL_Rect cline{x, y, 16, 1};
            SDL_RenderFillRect(ren, &cline);
        }
        if (lvl.at(tx, ty + 1) != 't') {
            SDL_SetRenderDrawColor(ren, 54, 52, 50, 255);
            SDL_Rect cshadow{x, y + 13, 16, 3};
            SDL_RenderFillRect(ren, &cshadow);
            // Полосатая предупреждающая лента у основания.
            for (int k = 0; k < 16; k += 8) {
                SDL_SetRenderDrawColor(ren, 196, 158, 42, 230);
                SDL_Rect warn{x + k, y + 8, 4, 5};
                SDL_RenderFillRect(ren, &warn);
                SDL_SetRenderDrawColor(ren, 34, 32, 30, 230);
                SDL_Rect warn2{x + k + 4, y + 8, 4, 5};
                SDL_RenderFillRect(ren, &warn2);
            }
        }

        SDL_SetRenderDrawColor(ren, 70, 68, 64, 180);
        SDL_RenderDrawLine(ren, x, y + 7, x + 15, y + 7);
        SDL_SetRenderDrawColor(ren, 66, 64, 62, 160);
        SDL_RenderDrawLine(ren, x + 15, y, x + 15, y + 15);
        SDL_SetRenderDrawColor(ren, 132, 128, 118, 130);
        SDL_Rect cchip{x + 3, y + 10, 4, 1};
        SDL_RenderFillRect(ren, &cchip);
        return;
    }

    if (levelIndex == 4) {
        // Лесопилка: штабель брёвен с торцами и корой.
        uint32_t lh = hash2(tx, ty);
        SDL_SetRenderDrawColor(ren, 58, 40, 26, 255);
        SDL_Rect lr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &lr);
        if (lvl.at(tx, ty - 1) != 't') {
            SDL_SetRenderDrawColor(ren, 92, 66, 42, 255);
            SDL_Rect ltop{x, y, 16, 4};
            SDL_RenderFillRect(ren, &ltop);
        }
        if (lvl.at(tx, ty + 1) != 't') {
            SDL_SetRenderDrawColor(ren, 30, 20, 13, 255);
            SDL_Rect lbot{x, y + 13, 16, 3};
            SDL_RenderFillRect(ren, &lbot);
        }
        SDL_SetRenderDrawColor(ren, 36, 24, 15, 220);
        SDL_RenderDrawLine(ren, x, y + 7 + static_cast<int>(lh % 3),
                           x + 15, y + 7 + static_cast<int>(lh % 3));
        fillCircle(x + 11, y + 5, 3, SDL_Color{146, 108, 66, 255});
        fillCircle(x + 11, y + 5, 1, SDL_Color{94, 64, 38, 255});
        SDL_SetRenderDrawColor(ren, 44, 58, 36, 150);
        SDL_Rect lmoss{x + 2, y + 10, 5, 2};
        SDL_RenderFillRect(ren, &lmoss);
        return;
    }

    if (levelIndex == 5) {
        if (ty < 15) {
            // Платформа: деревянная скамья с чугунными ножками.
            SDL_SetRenderDrawColor(ren, 94, 62, 38, 255);
            SDL_Rect bench{x, y, 16, 16};
            SDL_RenderFillRect(ren, &bench);
            if (lvl.at(tx, ty - 1) != 't') {
                SDL_SetRenderDrawColor(ren, 146, 98, 54, 255);
                SDL_Rect seat{x, y, 16, 5};
                SDL_RenderFillRect(ren, &seat);
                SDL_SetRenderDrawColor(ren, 184, 132, 72, 255);
                SDL_Rect shine{x, y, 16, 1};
                SDL_RenderFillRect(ren, &shine);
            }
            if (lvl.at(tx, ty + 1) != 't') {
                SDL_SetRenderDrawColor(ren, 40, 32, 28, 255);
                SDL_Rect legL{x + 2, y + 6, 3, 10};
                SDL_Rect legR{x + 11, y + 6, 3, 10};
                SDL_RenderFillRect(ren, &legL);
                SDL_RenderFillRect(ren, &legR);
            }
            SDL_SetRenderDrawColor(ren, 70, 46, 30, 180);
            SDL_RenderDrawLine(ren, x, y + 7, x + 15, y + 7);
        } else {
            // Пути: забытый багаж — фанерный чемодан с металлическими углами.
            SDL_SetRenderDrawColor(ren, 70, 52, 34, 255);
            SDL_Rect crate{x, y, 16, 16};
            SDL_RenderFillRect(ren, &crate);
            if (lvl.at(tx, ty - 1) != 't') {
                SDL_SetRenderDrawColor(ren, 106, 80, 50, 255);
                SDL_Rect lid{x, y, 16, 4};
                SDL_RenderFillRect(ren, &lid);
            }
            if (lvl.at(tx, ty + 1) != 't') {
                SDL_SetRenderDrawColor(ren, 42, 30, 20, 255);
                SDL_Rect bottom{x, y + 13, 16, 3};
                SDL_RenderFillRect(ren, &bottom);
            }
            SDL_SetRenderDrawColor(ren, 142, 132, 110, 220);
            SDL_Rect band{x, y + 6, 16, 1};
            SDL_RenderFillRect(ren, &band);
            SDL_SetRenderDrawColor(ren, 38, 28, 20, 220);
            SDL_Rect handle{x + 6, y + 5, 4, 2};
            SDL_RenderFillRect(ren, &handle);
            fillCircle(x + 13, y + 11, 1, SDL_Color{170, 158, 132, 255});
        }
        return;
    }

    if (levelIndex == 6) {
        // Особняк: накрытая тёмной тканью мебель и тяжёлые шкафы.
        uint32_t th = hash2(tx, ty);
        SDL_SetRenderDrawColor(ren, 52, 36, 27, 255);
        SDL_Rect cr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &cr);
        if (lvl.at(tx, ty - 1) != 't') {
            SDL_SetRenderDrawColor(ren, 92, 72, 54, 255);
            SDL_Rect ctop{x, y, 16, 5};
            SDL_RenderFillRect(ren, &ctop);
            SDL_SetRenderDrawColor(ren, 142, 112, 70, 255);
            SDL_Rect cline{x, y, 16, 1};
            SDL_RenderFillRect(ren, &cline);
        }
        if (lvl.at(tx, ty + 1) != 't') {
            SDL_SetRenderDrawColor(ren, 28, 19, 15, 255);
            SDL_Rect cshadow{x, y + 13, 16, 3};
            SDL_RenderFillRect(ren, &cshadow);
            SDL_SetRenderDrawColor(ren, 42, 28, 20, 255);
            SDL_Rect clegL{x + 2, y + 6, 3, 10};
            SDL_Rect clegR{x + 11, y + 6, 3, 10};
            SDL_RenderFillRect(ren, &clegL);
            SDL_RenderFillRect(ren, &clegR);
        }
        // Пыльная ткань и латунная ручка.
        SDL_SetRenderDrawColor(ren, 74, 58, 46, 120);
        SDL_Rect cloth{x + 2, y + 7 + static_cast<int>(th % 3), 12, 5};
        SDL_RenderFillRect(ren, &cloth);
        fillCircle(x + 8, y + 8, 1, SDL_Color{170, 134, 74, 255});
        return;
    }

    if (levelIndex == 7) {
        // Крыша: вентиляционный блок с решёткой и красной лампой.
        uint32_t th = hash2(tx, ty);
        SDL_SetRenderDrawColor(ren, 56, 60, 72, 255);
        SDL_Rect cr{x, y, 16, 16};
        SDL_RenderFillRect(ren, &cr);
        if (lvl.at(tx, ty - 1) != 't') {
            SDL_SetRenderDrawColor(ren, 92, 98, 114, 255);
            SDL_Rect ctop{x, y, 16, 4};
            SDL_RenderFillRect(ren, &ctop);
            SDL_SetRenderDrawColor(ren, 132, 140, 158, 255);
            SDL_Rect cline{x, y, 16, 1};
            SDL_RenderFillRect(ren, &cline);
            // Красная лампа на крышке блока.
            float blink = 0.5f + 0.5f * std::sin(timeSec * 2.2f + tx);
            fillCircle(x + 12, y + 2, 1,
                       SDL_Color{236, 74, 66,
                                 static_cast<Uint8>(130 + 110 * blink)});
        }
        // Тёмная решётка.
        SDL_SetRenderDrawColor(ren, 32, 35, 44, 255);
        for (int i = 0; i < 4; ++i) {
            SDL_Rect slot{x + 2, y + 5 + i * 3, 12, 1};
            SDL_RenderFillRect(ren, &slot);
        }
        if (lvl.at(tx, ty + 1) != 't') {
            SDL_SetRenderDrawColor(ren, 30, 32, 40, 255);
            SDL_Rect cshadow{x, y + 13, 16, 3};
            SDL_RenderFillRect(ren, &cshadow);
        }
        if ((th >> 4) % 4 == 0) {
            SDL_SetRenderDrawColor(ren, 122, 82, 48, 150);
            SDL_Rect rust{x + 2 + static_cast<int>(th % 8), y + 8, 3, 4};
            SDL_RenderFillRect(ren, &rust);
        }
        return;
    }

    SDL_SetRenderDrawColor(ren, 76, 47, 30, 255);
    SDL_Rect r{x, y, 16, 16};
    SDL_RenderFillRect(ren, &r);
    if (lvl.at(tx, ty - 1) != 't') {
        SDL_SetRenderDrawColor(ren, 138, 88, 48, 255);
        SDL_Rect top{x, y, 16, 5};
        SDL_RenderFillRect(ren, &top);
        SDL_SetRenderDrawColor(ren, 176, 120, 68, 255);
        SDL_Rect line{x, y, 16, 1};
        SDL_RenderFillRect(ren, &line);
    }
    if (lvl.at(tx, ty + 1) != 't') {
        SDL_SetRenderDrawColor(ren, 50, 30, 22, 255);
        SDL_Rect shadow{x, y + 13, 16, 3};
        SDL_RenderFillRect(ren, &shadow);
        SDL_SetRenderDrawColor(ren, 60, 38, 26, 255);
        SDL_Rect legL{x + 2, y + 5, 3, 11};
        SDL_Rect legR{x + 11, y + 5, 3, 11};
        SDL_RenderFillRect(ren, &legL);
        SDL_RenderFillRect(ren, &legR);
    }
    SDL_SetRenderDrawColor(ren, 102, 64, 38, 120);
    SDL_Rect grain{x + 3, y + 8, 10, 1};
    SDL_RenderFillRect(ren, &grain);
}

void Game::drawStumpTile(int x, int y, int tx, int ty)
{
    const bool top = (lvl.at(tx, ty - 1) != 'u');
    const bool bottom = (lvl.at(tx, ty + 1) != 'u');
    const uint32_t sh = hash2(tx, ty);

    // Старый пень: тёмная кора с трещинами и светлый спил сверху.
    SDL_SetRenderDrawColor(ren, 84, 58, 36, 255);
    SDL_Rect trunk{x, y, 16, 16};
    SDL_RenderFillRect(ren, &trunk);

    SDL_SetRenderDrawColor(ren, 58, 40, 26, 255);
    SDL_RenderDrawLine(ren, x + 2, y, x + 2, y + 15);
    SDL_RenderDrawLine(ren, x + 6, y + 1, x + 6, y + 15);
    SDL_RenderDrawLine(ren, x + 11, y, x + 11, y + 15);
    SDL_RenderDrawLine(ren, x + 14, y + 2, x + 14, y + 15);

    SDL_SetRenderDrawColor(ren, 108, 78, 48, 120);
    for (int i = 0; i < 3; ++i) {
        int gy = y + 3 + static_cast<int>((sh >> (i * 4)) % 10);
        SDL_Rect grain{x + 1 + static_cast<int>((sh >> (i * 3)) % 3), gy, 5, 1};
        SDL_RenderFillRect(ren, &grain);
    }

    if (top) {
        // Спил с годовыми кольцами.
        SDL_SetRenderDrawColor(ren, 156, 118, 72, 255);
        SDL_Rect cut{x + 1, y + 1, 14, 5};
        SDL_RenderFillRect(ren, &cut);
        SDL_SetRenderDrawColor(ren, 188, 148, 94, 255);
        SDL_Rect cutLight{x + 3, y + 2, 10, 2};
        SDL_RenderFillRect(ren, &cutLight);
        SDL_SetRenderDrawColor(ren, 108, 76, 44, 220);
        SDL_Rect ring{x + 5, y + 2, 6, 3};
        SDL_RenderDrawRect(ren, &ring);
        fillCircle(x + 8, y + 3, 1, SDL_Color{74, 50, 30, 255});
        // Мох по краю.
        SDL_SetRenderDrawColor(ren, 72, 96, 52, 180);
        SDL_Rect moss{x + 2, y + 5, 4, 1};
        SDL_RenderFillRect(ren, &moss);
    }

    if (bottom) {
        SDL_SetRenderDrawColor(ren, 46, 32, 22, 255);
        SDL_Rect root{x, y + 13, 16, 3};
        SDL_RenderFillRect(ren, &root);
        SDL_SetRenderDrawColor(ren, 64, 44, 28, 200);
        SDL_Rect rootL{x + 1, y + 15, 5, 1};
        SDL_Rect rootR{x + 10, y + 15, 5, 1};
        SDL_RenderFillRect(ren, &rootL);
        SDL_RenderFillRect(ren, &rootR);
    }
}

void Game::drawStepTile(int x, int y, int tx, int ty)
{
    (void)ty;
    if (levelIndex == 1) {
        // Технический этаж: стальная ступень с жёлтой кромкой.
        SDL_SetRenderDrawColor(ren, 78, 84, 86, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 128, 134, 136, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 170, 132, 40, 255);
        SDL_Rect sstripe{x, y + 2, 16, 1};
        SDL_RenderFillRect(ren, &sstripe);
        SDL_SetRenderDrawColor(ren, 42, 46, 48, 255);
        SDL_Rect slow{x, y + 6, 16, 2};
        SDL_RenderFillRect(ren, &slow);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 36, 40, 42, 255);
            SDL_Rect scap{x, y, 2, 8};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 36, 40, 42, 255);
            SDL_Rect scap{x + 14, y, 2, 8};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    if (levelIndex == 2) {
        // Вестибюль: мраморный карниз-платформа с золотой кромкой.
        SDL_SetRenderDrawColor(ren, 44, 38, 34, 255);
        SDL_Rect sbase{x, y + 7, 16, 3};
        SDL_RenderFillRect(ren, &sbase);
        SDL_SetRenderDrawColor(ren, 138, 128, 112, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 188, 178, 158, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 170, 134, 66, 255);
        SDL_Rect strim{x, y + 3, 16, 1};
        SDL_RenderFillRect(ren, &strim);
        SDL_SetRenderDrawColor(ren, 106, 98, 84, 255);
        SDL_Rect svein{x + 3, y + 5, 9, 1};
        SDL_RenderFillRect(ren, &svein);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 78, 70, 60, 255);
            SDL_Rect scap{x, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 78, 70, 60, 255);
            SDL_Rect scap{x + 14, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    if (levelIndex == 3) {
        // Парковка: бетонный бортик с металлической кромкой и разметкой.
        SDL_SetRenderDrawColor(ren, 30, 32, 34, 255);
        SDL_Rect sbase{x, y + 7, 16, 3};
        SDL_RenderFillRect(ren, &sbase);
        SDL_SetRenderDrawColor(ren, 84, 88, 92, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 128, 134, 138, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 196, 158, 48, 255);
        SDL_Rect sstripe{x + 2, y + 4, 5, 1};
        SDL_RenderFillRect(ren, &sstripe);
        SDL_SetRenderDrawColor(ren, 58, 62, 64, 255);
        SDL_Rect slow{x, y + 6, 16, 2};
        SDL_RenderFillRect(ren, &slow);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 54, 58, 60, 255);
            SDL_Rect scap{x, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 54, 58, 60, 255);
            SDL_Rect scap{x + 14, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    if (levelIndex == 4) {
        // Лесопилка: грубая доска с ржавыми гвоздями и щепой.
        SDL_SetRenderDrawColor(ren, 30, 21, 14, 255);
        SDL_Rect sbase{x, y + 7, 16, 3};
        SDL_RenderFillRect(ren, &sbase);
        SDL_SetRenderDrawColor(ren, 86, 58, 36, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 132, 92, 54, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 48, 32, 20, 255);
        SDL_Rect slow{x, y + 6, 16, 2};
        SDL_RenderFillRect(ren, &slow);
        SDL_SetRenderDrawColor(ren, 28, 20, 14, 255);
        SDL_Rect sn1{x + 3, y + 3, 1, 1};
        SDL_Rect sn2{x + 11, y + 3, 1, 1};
        SDL_RenderFillRect(ren, &sn1);
        SDL_RenderFillRect(ren, &sn2);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 40, 27, 17, 255);
            SDL_Rect scap{x, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 40, 27, 17, 255);
            SDL_Rect scap{x + 14, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    if (levelIndex == 5) {
        // Вокзал: бетонный бортик платформы с жёлтой кромкой.
        SDL_SetRenderDrawColor(ren, 44, 40, 36, 255);
        SDL_Rect sbase{x, y + 7, 16, 3};
        SDL_RenderFillRect(ren, &sbase);
        SDL_SetRenderDrawColor(ren, 112, 106, 94, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 152, 144, 126, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 196, 158, 52, 255);
        SDL_Rect sstripe{x, y + 3, 16, 1};
        SDL_RenderFillRect(ren, &sstripe);
        SDL_SetRenderDrawColor(ren, 52, 48, 42, 255);
        SDL_Rect slow{x, y + 6, 16, 2};
        SDL_RenderFillRect(ren, &slow);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 58, 54, 48, 255);
            SDL_Rect scap{x, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 58, 54, 48, 255);
            SDL_Rect scap{x + 14, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    if (levelIndex == 6) {
        // Особняк: дубовая ступень с бархатной ковровой дорожкой.
        SDL_SetRenderDrawColor(ren, 28, 19, 14, 255);
        SDL_Rect sbase{x, y + 7, 16, 3};
        SDL_RenderFillRect(ren, &sbase);
        SDL_SetRenderDrawColor(ren, 88, 60, 38, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 138, 98, 58, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 112, 32, 40, 255);
        SDL_Rect carpet{x + 2, y + 2, 12, 3};
        SDL_RenderFillRect(ren, &carpet);
        SDL_SetRenderDrawColor(ren, 172, 134, 76, 180);
        SDL_Rect trim{x + 2, y + 2, 12, 1};
        SDL_RenderFillRect(ren, &trim);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 38, 25, 17, 255);
            SDL_Rect scap{x, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 38, 25, 17, 255);
            SDL_Rect scap{x + 14, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    if (levelIndex == 7) {
        // Крыша: деревянный настил на стальных кронштейнах.
        SDL_SetRenderDrawColor(ren, 26, 28, 40, 255);
        SDL_Rect sbase{x, y + 7, 16, 3};
        SDL_RenderFillRect(ren, &sbase);
        SDL_SetRenderDrawColor(ren, 78, 58, 42, 255);
        SDL_Rect sboard{x, y, 16, 7};
        SDL_RenderFillRect(ren, &sboard);
        SDL_SetRenderDrawColor(ren, 126, 104, 76, 255);
        SDL_Rect stop{x, y, 16, 2};
        SDL_RenderFillRect(ren, &stop);
        SDL_SetRenderDrawColor(ren, 54, 40, 30, 255);
        SDL_Rect sseam{x + 7, y + 2, 1, 5};
        SDL_RenderFillRect(ren, &sseam);
        SDL_SetRenderDrawColor(ren, 150, 162, 190, 90);
        SDL_Rect shine{x + 1, y + 1, 14, 1};
        SDL_RenderFillRect(ren, &shine);
        if (lvl.at(tx - 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 44, 48, 62, 255);
            SDL_Rect scap{x, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        if (lvl.at(tx + 1, ty) != 'S') {
            SDL_SetRenderDrawColor(ren, 44, 48, 62, 255);
            SDL_Rect scap{x + 14, y, 2, 10};
            SDL_RenderFillRect(ren, &scap);
        }
        return;
    }

    // Широкая деревянная ступень: доска у верхней кромки тайла.
    SDL_SetRenderDrawColor(ren, 92, 58, 34, 255);
    SDL_Rect board{x, y, 16, 7};
    SDL_RenderFillRect(ren, &board);
    SDL_SetRenderDrawColor(ren, 150, 100, 58, 255);
    SDL_Rect topEdge{x, y, 16, 2};
    SDL_RenderFillRect(ren, &topEdge);
    SDL_SetRenderDrawColor(ren, 60, 38, 24, 255);
    SDL_Rect lowEdge{x, y + 6, 16, 2};
    SDL_RenderFillRect(ren, &lowEdge);

    // Торец с одной стороны ступени — как у настоящей лестницы.
    if (lvl.at(tx - 1, ty) != 'S') {
        SDL_SetRenderDrawColor(ren, 44, 28, 18, 255);
        SDL_Rect cap{x, y, 2, 8};
        SDL_RenderFillRect(ren, &cap);
    }
    if (lvl.at(tx + 1, ty) != 'S') {
        SDL_SetRenderDrawColor(ren, 44, 28, 18, 255);
        SDL_Rect cap{x + 14, y, 2, 8};
        SDL_RenderFillRect(ren, &cap);
    }
    if (lvl.at(tx, ty - 1) == 'S' || lvl.at(tx, ty + 1) == 'S') {
        SDL_SetRenderDrawColor(ren, 74, 46, 28, 210);
        SDL_Rect grain{x + 3, y + 3, 10, 1};
        SDL_RenderFillRect(ren, &grain);
    }
}

void Game::drawLadder(int x, int y)
{
    if (levelIndex == 1) {
        // Технический этаж: сварная стальная лестница.
        SDL_SetRenderDrawColor(ren, 96, 102, 104, 255);
        SDL_Rect mrailL{x + 4, y, 2, 16};
        SDL_Rect mrailR{x + 11, y, 2, 16};
        SDL_RenderFillRect(ren, &mrailL);
        SDL_RenderFillRect(ren, &mrailR);
        SDL_SetRenderDrawColor(ren, 138, 144, 146, 255);
        SDL_Rect mrung1{x + 4, y + 3, 9, 2};
        SDL_Rect mrung2{x + 4, y + 10, 9, 2};
        SDL_RenderFillRect(ren, &mrung1);
        SDL_RenderFillRect(ren, &mrung2);
        SDL_SetRenderDrawColor(ren, 56, 60, 62, 140);
        SDL_Rect mshade{x + 12, y, 1, 16};
        SDL_RenderFillRect(ren, &mshade);
        return;
    }

    if (levelIndex == 2) {
        // Вестибюль: латунная лестница.
        SDL_SetRenderDrawColor(ren, 142, 112, 58, 255);
        SDL_Rect railL{x + 4, y, 2, 16};
        SDL_Rect railR{x + 11, y, 2, 16};
        SDL_RenderFillRect(ren, &railL);
        SDL_RenderFillRect(ren, &railR);
        SDL_SetRenderDrawColor(ren, 186, 152, 82, 255);
        SDL_Rect rung1{x + 4, y + 3, 9, 2};
        SDL_Rect rung2{x + 4, y + 10, 9, 2};
        SDL_RenderFillRect(ren, &rung1);
        SDL_RenderFillRect(ren, &rung2);
        SDL_SetRenderDrawColor(ren, 84, 62, 32, 140);
        SDL_Rect shadeL{x + 12, y, 1, 16};
        SDL_RenderFillRect(ren, &shadeL);
        return;
    }

    if (levelIndex == 5) {
        // Вокзал: ржавая металлическая лестница с широкими перекладинами.
        SDL_SetRenderDrawColor(ren, 82, 78, 72, 255);
        SDL_Rect mrailL{x + 3, y, 3, 16};
        SDL_Rect mrailR{x + 11, y, 3, 16};
        SDL_RenderFillRect(ren, &mrailL);
        SDL_RenderFillRect(ren, &mrailR);
        SDL_SetRenderDrawColor(ren, 118, 112, 102, 255);
        SDL_Rect mrung1{x + 3, y + 4, 11, 2};
        SDL_Rect mrung2{x + 3, y + 11, 11, 2};
        SDL_RenderFillRect(ren, &mrung1);
        SDL_RenderFillRect(ren, &mrung2);
        SDL_SetRenderDrawColor(ren, 134, 84, 46, 170);
        SDL_Rect rust1{x + 4, y + 1, 1, 5};
        SDL_Rect rust2{x + 12, y + 8, 1, 6};
        SDL_RenderFillRect(ren, &rust1);
        SDL_RenderFillRect(ren, &rust2);
        SDL_SetRenderDrawColor(ren, 42, 40, 38, 160);
        SDL_Rect mshade{x + 13, y, 1, 16};
        SDL_RenderFillRect(ren, &mshade);
        return;
    }

    SDL_SetRenderDrawColor(ren, 132, 92, 50, 255);
    SDL_Rect railL{x + 4, y, 2, 16};
    SDL_Rect railR{x + 11, y, 2, 16};
    SDL_RenderFillRect(ren, &railL);
    SDL_RenderFillRect(ren, &railR);
    SDL_SetRenderDrawColor(ren, 174, 126, 70, 255);
    SDL_Rect rung1{x + 4, y + 3, 9, 2};
    SDL_Rect rung2{x + 4, y + 10, 9, 2};
    SDL_RenderFillRect(ren, &rung1);
    SDL_RenderFillRect(ren, &rung2);
    SDL_SetRenderDrawColor(ren, 70, 44, 24, 120);
    SDL_Rect shadeL{x + 12, y, 1, 16};
    SDL_RenderFillRect(ren, &shadeL);
}

void Game::drawPitTile(int x, int y, int tx, int ty)
{
    // На крыше особняка '.' — это открытое небо: фон уже нарисован,
    // никаких провалов и колодцев здесь нет.
    if (levelIndex == 7) return;

    bool edgeL = (tx > 0 && lvl.at(tx - 1, ty) == '=');
    bool edgeR = (tx + 1 < lvl.w && lvl.at(tx + 1, ty) == '=');
    if (!edgeL && !edgeR) return;

    if (levelIndex == 2) {
        // Мраморный пол вестибюля обрывается в тёмную шахту.
        SDL_SetRenderDrawColor(ren, 24, 20, 22, 255);
        SDL_Rect top{x, y, 16, 5};
        SDL_RenderFillRect(ren, &top);
        SDL_SetRenderDrawColor(ren, 15, 13, 15, 255);
        SDL_Rect mid{x, y + 5, 16, 5};
        SDL_RenderFillRect(ren, &mid);
        SDL_SetRenderDrawColor(ren, 7, 6, 8, 255);
        SDL_Rect deep{x, y + 10, 16, 6};
        SDL_RenderFillRect(ren, &deep);
        SDL_SetRenderDrawColor(ren, 96, 88, 76, 255);
        if (edgeL) {
            SDL_Rect e{x, y, 3, 4};
            SDL_Rect e2{x + 3, y + 1, 2, 2};
            SDL_RenderFillRect(ren, &e);
            SDL_RenderFillRect(ren, &e2);
        }
        if (edgeR) {
            SDL_Rect e{x + 13, y, 3, 4};
            SDL_Rect e2{x + 11, y + 1, 2, 2};
            SDL_RenderFillRect(ren, &e);
            SDL_RenderFillRect(ren, &e2);
        }
        return;
    }

    if (levelIndex == 5) {
        // На путях пол обрывается в тёмный тоннель: балласт осыпался,
        // рельсы повисли над пустотой.
        SDL_SetRenderDrawColor(ren, 22, 20, 22, 255);
        SDL_Rect top{x, y, 16, 5};
        SDL_RenderFillRect(ren, &top);
        SDL_SetRenderDrawColor(ren, 14, 13, 15, 255);
        SDL_Rect mid{x, y + 5, 16, 5};
        SDL_RenderFillRect(ren, &mid);
        SDL_SetRenderDrawColor(ren, 6, 6, 8, 255);
        SDL_Rect deep{x, y + 10, 16, 6};
        SDL_RenderFillRect(ren, &deep);

        // Край провала — ровный обрыв балласта без светлых накладок и
        // крюков: они при прокрутке камеры выглядели как графический баг.
        // x и y здесь уже экранные, поэтому рисуем прямоугольниками.
        if (edgeL) {
            SDL_SetRenderDrawColor(ren, 40, 39, 35, 255);
            SDL_Rect cut{x, y, 2, 16};
            SDL_RenderFillRect(ren, &cut);
        }
        if (edgeR) {
            SDL_SetRenderDrawColor(ren, 40, 39, 35, 255);
            SDL_Rect cut{x + 14, y, 2, 16};
            SDL_RenderFillRect(ren, &cut);
        }
        return;
    }

    if (levelIndex == 6) {
        // Пролом в паркете особняка: доски обломились, внизу темнота.
        SDL_SetRenderDrawColor(ren, 20, 15, 16, 255);
        SDL_Rect top{x, y, 16, 5};
        SDL_RenderFillRect(ren, &top);
        SDL_SetRenderDrawColor(ren, 13, 10, 11, 255);
        SDL_Rect mid{x, y + 5, 16, 5};
        SDL_RenderFillRect(ren, &mid);
        SDL_SetRenderDrawColor(ren, 6, 5, 6, 255);
        SDL_Rect deep{x, y + 10, 16, 6};
        SDL_RenderFillRect(ren, &deep);

        SDL_SetRenderDrawColor(ren, 82, 56, 34, 255);
        if (edgeL) {
            SDL_Rect e{x, y, 3, 4};
            SDL_Rect e2{x + 3, y + 1, 2, 2};
            SDL_RenderFillRect(ren, &e);
            SDL_RenderFillRect(ren, &e2);
        }
        if (edgeR) {
            SDL_Rect e{x + 13, y, 3, 4};
            SDL_Rect e2{x + 11, y + 1, 2, 2};
            SDL_RenderFillRect(ren, &e);
            SDL_RenderFillRect(ren, &e2);
        }
        return;
    }

    // Провал в полу: тёмный колодец с обломанными краями.
    SDL_SetRenderDrawColor(ren, 20, 14, 18, 255);
    SDL_Rect top{x, y, 16, 5};
    SDL_RenderFillRect(ren, &top);
    SDL_SetRenderDrawColor(ren, 13, 9, 12, 255);
    SDL_Rect mid{x, y + 5, 16, 5};
    SDL_RenderFillRect(ren, &mid);
    SDL_SetRenderDrawColor(ren, 6, 4, 7, 255);
    SDL_Rect deep{x, y + 10, 16, 6};
    SDL_RenderFillRect(ren, &deep);

    // тусклые кирпичи на дне
    SDL_SetRenderDrawColor(ren, 42, 28, 24, 255);
    SDL_Rect b1{x + 3, y + 12, 4, 2};
    SDL_Rect b2{x + 10, y + 13, 3, 2};
    SDL_RenderFillRect(ren, &b1);
    SDL_RenderFillRect(ren, &b2);

    // обломанные доски по краям
    SDL_SetRenderDrawColor(ren, 104, 66, 38, 255);
    if (edgeL) {
        SDL_Rect e{x, y, 2, 4};
        SDL_Rect e2{x + 2, y, 1, 2};
        SDL_RenderFillRect(ren, &e);
        SDL_RenderFillRect(ren, &e2);
    }
    if (edgeR) {
        SDL_Rect e{x + 14, y, 2, 4};
        SDL_Rect e2{x + 13, y, 1, 2};
        SDL_RenderFillRect(ren, &e);
        SDL_RenderFillRect(ren, &e2);
    }
}

void Game::drawRugs()
{
    // На техническом этаже вместо ковров — жёлто-чёрная разметка.
    if (levelIndex == 1) {
        for (const RectF& rug : rugs) {
            fillW(rug.x, rug.y, rug.w, rug.h, SDL_Color{134, 102, 30, 235});
            for (float px = rug.x + 2; px < rug.x + rug.w - 2; px += 10)
                fillW(px, rug.y, 5, rug.h, SDL_Color{30, 28, 24, 235});
            fillW(rug.x, rug.y, rug.w, 1, SDL_Color{196, 160, 70, 200});
        }
        return;
    }

    if (levelIndex == 6) {
        // Особняк: тёмно-винные ковры с золотой каймой и потёртыми краями.
        for (const RectF& rug : rugs) {
            fillW(rug.x, rug.y, rug.w, rug.h, SDL_Color{70, 22, 30, 235});
            fillW(rug.x + 2, rug.y + 1, rug.w - 4, rug.h - 2,
                  SDL_Color{92, 30, 38, 235});
            fillW(rug.x + 4, rug.y + 2, rug.w - 8, 1,
                  SDL_Color{176, 136, 74, 150});
            fillW(rug.x + 1, rug.y, rug.w - 2, 1,
                  SDL_Color{156, 116, 62, 170});
            for (float px = rug.x + 14; px < rug.x + rug.w - 10; px += 24)
                fillW(px, rug.y + 2, 3, 2, SDL_Color{176, 138, 78, 90});
            // Ветхие проплешины.
            for (float px = rug.x + 8; px < rug.x + rug.w - 8; px += 31)
                fillW(px, rug.y + 3, 4, 1, SDL_Color{44, 18, 24, 140});
        }
        return;
    }

    for (const RectF& rug : rugs) {
        fillW(rug.x, rug.y, rug.w, rug.h, SDL_Color{108, 30, 38, 235});
        fillW(rug.x + 2, rug.y + 1, rug.w - 4, rug.h - 2, SDL_Color{132, 42, 48, 235});
        fillW(rug.x + 3, rug.y + 2, rug.w - 6, 1, SDL_Color{214, 168, 86, 160});
        fillW(rug.x, rug.y, rug.w, 1, SDL_Color{196, 152, 80, 190});
        for (float px = rug.x + 12; px < rug.x + rug.w - 8; px += 22) {
            fillW(px, rug.y + 2, 2, 2, SDL_Color{198, 160, 88, 120});
        }
    }
}

} // namespace kolek
