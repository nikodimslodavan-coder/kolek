#include "game/game.h"
#include "net/net.h"
#include "rendering/font.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace kolek {

namespace {

void panelBox(SDL_Renderer* ren, int x, int y, int w, int h,
              SDL_Color fill, SDL_Color border)
{
    SDL_SetRenderDrawColor(ren, fill.r, fill.g, fill.b, fill.a);
    SDL_Rect r{x, y, w, h};
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, border.a);
    SDL_RenderDrawRect(ren, &r);
}

const char* avatarName(int avatar)
{
    static const char* names[AVATAR_COUNT] = {
        "КОЛЯН", "ЛЁХА", "ТОЛЯН", "СЕРЫЙ", "МАКС", "ДИМОН"
    };
    return names[(avatar % AVATAR_COUNT + AVATAR_COUNT) % AVATAR_COUNT];
}

} // namespace

void Game::drawAvatarIcon(int avatar, int x, int y, int scale)
{
    if (scale < 1) scale = 1;
    Palette p = avatarPalette(avatar);
    auto box = [&](int bx, int by, int bw, int bh, SDL_Color c) {
        SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
        SDL_Rect r{x + bx * scale, y + by * scale, bw * scale, bh * scale};
        SDL_RenderFillRect(ren, &r);
    };

    int av = (avatar % AVATAR_COUNT + AVATAR_COUNT) % AVATAR_COUNT;

    // тень
    box(3, 45, 20, 2, SDL_Color{0, 0, 0, 70});

    // ноги и башмаки
    box(5, 29, 6, 13, p.pants);
    box(15, 29, 6, 13, p.pants);
    box(4, 41, 8, 4, p.shoe);
    box(14, 41, 8, 4, p.shoe);

    // руки
    box(0, 16, 4, 12, p.coatDark);
    box(22, 16, 4, 12, p.coatDark);

    // туловище и шарф
    box(3, 14, 20, 16, p.coat);
    box(3, 14, 3, 16, p.coatDark);
    box(2, 14, 22, 3, p.accent);
    box(23, 17, 3, 5, p.accent);

    // голова
    box(6, 2, 14, 12, p.skin);
    box(5, 0, 16, 4, p.hair);
    box(5, 2, 3, 5, p.hair);
    // глаз
    box(17, 6, 2, 3, p.eye);

    // причёска/аксессуары, чтобы все шесть героев различались
    if (av == 0) {
        box(18, 0, 3, 2, p.hair);
    } else if (av == 1) {
        box(4, -2, 18, 5, SDL_Color{178, 54, 48, 255});
        box(21, 2, 5, 2, SDL_Color{140, 38, 34, 255});
    } else if (av == 2) {
        box(4, -2, 18, 6, SDL_Color{42, 66, 48, 255});
        box(4, 3, 18, 2, SDL_Color{28, 48, 34, 255});
    } else if (av == 3) {
        box(14, 5, 8, 2, SDL_Color{24, 22, 28, 255});
        box(15, 7, 3, 2, SDL_Color{180, 224, 240, 180});
        box(20, 7, 2, 2, SDL_Color{180, 224, 240, 180});
    } else if (av == 4) {
        box(8, 10, 10, 4, SDL_Color{26, 20, 18, 255});
        box(7, 11, 3, 3, SDL_Color{26, 20, 18, 255});
    } else {
        box(4, -3, 18, 4, SDL_Color{40, 38, 44, 255});
        box(19, -1, 8, 2, SDL_Color{40, 38, 44, 255});
        box(3, 15, 20, 2, SDL_Color{196, 158, 68, 255});
    }
}

void Game::drawMultiplayerScreen()
{
    SDL_SetRenderDrawColor(ren, 8, 5, 10, 205);
    SDL_RenderFillRect(ren, nullptr);

    SDL_SetRenderDrawColor(ren, 214, 174, 92, 140);
    SDL_Rect l1{36, 34, VIEW_W - 72, 1};
    SDL_Rect l2{36, 182, VIEW_W - 72, 1};
    SDL_RenderFillRect(ren, &l1);
    SDL_RenderFillRect(ren, &l2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 12, "СЕТЕВАЯ ИГРА", 2,
                              SDL_Color{255, 222, 130, 255});

    pixfont::drawText(ren, 30, 56, "ИМЯ", 1, SDL_Color{196, 176, 148, 255});
    panelBox(ren, 92, 50, 196, 20, SDL_Color{20, 15, 22, 210},
             textEdit == 1 ? SDL_Color{255, 214, 120, 255}
                           : SDL_Color{120, 96, 56, 220});
    std::string shown = playerName;
    if (textEdit == 1 && std::fmod(titleBlink, 1.0f) < 0.55f) shown += "_";
    pixfont::drawText(ren, 100, 56, shown, 1,
                      SDL_Color{246, 236, 214, 255}, false);
    pixfont::drawText(ren, 296, 56, "НАЖМИТЕ, ЧТОБЫ ИЗМЕНИТЬ", 1,
                      SDL_Color{140, 130, 118, 220}, false);

    pixfont::drawText(ren, 30, 86, "ГЕРОЙ", 1, SDL_Color{196, 176, 148, 255});
    for (int i = 0; i < AVATAR_COUNT; ++i) {
        const SDL_Rect& slot = touch.rect[TB_AV0 + i];
        bool sel = (i == avatarIndex);
        panelBox(ren, slot.x, slot.y, slot.w, slot.h,
                 sel ? SDL_Color{72, 56, 28, 220} : SDL_Color{16, 12, 18, 170},
                 sel ? SDL_Color{255, 214, 120, 255}
                     : SDL_Color{104, 88, 64, 170});
        drawAvatarIcon(i, slot.x + (slot.w - 26) / 2, slot.y + 4, 1);
        if (sel) {
            pixfont::drawTextCentered(ren, slot.x + slot.w / 2,
                                      slot.y + slot.h + 2, avatarName(i), 1,
                                      SDL_Color{255, 226, 150, 255}, false);
        }
    }

    // Кнопки создания и поиска лобби. На Android поверх них рисуются
    // сенсорные рамки, на настольной версии они видны как обычные панели.
    auto actionButton = [&](int button, const char* label, bool selected) {
        const SDL_Rect& r = touch.rect[button];
        bool down = touch.enabled && touch.held[button];
        panelBox(ren, r.x, r.y, r.w, r.h,
                 down ? SDL_Color{82, 62, 30, 235}
                      : (selected ? SDL_Color{64, 50, 24, 220}
                                  : SDL_Color{18, 14, 20, 210}),
                 selected ? SDL_Color{255, 214, 120, 255}
                          : SDL_Color{120, 100, 68, 220});
        pixfont::drawTextCentered(ren, r.x + r.w / 2,
                                  r.y + (r.h - 7) / 2, label, 1,
                                  selected ? SDL_Color{255, 232, 160, 255}
                                           : SDL_Color{214, 202, 184, 255},
                                  false);
    };
    actionButton(TB_HOST, "СОЗДАТЬ ЛОББИ", mpFocus == 1);
    actionButton(TB_JOIN, "НАЙТИ ЛОББИ", mpFocus == 2);

    pixfont::drawTextCentered(ren, VIEW_W / 2, 236,
                              netStatus.empty() ? "ВЫБЕРИТЕ ИМЯ И ГЕРОЯ" : netStatus,
                              1, SDL_Color{196, 176, 148, 255}, false);
    pixfont::drawTextCentered(ren, VIEW_W / 2, 252,
                              netSupported()
                                  ? "ХОСТ ВЫБИРАЕТ КООП ИЛИ DEATHMATCH В ЛОББИ"
                                  : "СЕТЕВАЯ ИГРА ДОСТУПНА ТОЛЬКО НА ANDROID",
                              1, SDL_Color{136, 126, 116, 220}, false);
}

void Game::drawLobbyChat()
{
    // Собираем последние строки чата и рисуем их снизу вверх.
    std::vector<std::string> lines;
    for (const ChatLine& msg : netChat) {
        std::string full = msg.sender + ": " + msg.text;
        std::vector<std::string> wrapped = pixfont::wrapText(full, 35);
        for (const std::string& line : wrapped) lines.push_back(line);
    }
    const int maxLines = 13;
    if (static_cast<int>(lines.size()) > maxLines)
        lines.erase(lines.begin(), lines.end() - maxLines);
    int y = 168;
    for (int i = static_cast<int>(lines.size()) - 1; i >= 0; --i) {
        pixfont::drawText(ren, 250, y, lines[i], 1,
                          SDL_Color{214, 202, 184, 240}, false);
        y -= 9;
        if (y < 44) break;
    }
    if (lines.empty())
        pixfont::drawText(ren, 250, 58, "СООБЩЕНИЙ ПОКА НЕТ", 1,
                          SDL_Color{128, 118, 108, 220}, false);
}

void Game::drawLobbyScreen()
{
    SDL_SetRenderDrawColor(ren, 8, 5, 10, 205);
    SDL_RenderFillRect(ren, nullptr);

    pixfont::drawText(ren, 16, 8, "ЛОББИ", 2, SDL_Color{255, 222, 130, 255});
    std::string who = "ВЫ: " + playerName;
    pixfont::drawText(ren, 92, 12, who, 1, SDL_Color{196, 176, 148, 255}, false);

    if (!netStatus.empty()) {
        int tw = pixfont::textWidth(netStatus, 1);
        pixfont::drawText(ren, std::max(96, VIEW_W - tw - 46), 12, netStatus, 1,
                          SDL_Color{150, 200, 150, 230}, false);
    }

    // Режим матча: хост переключает стрелками или касанием.
    const bool dmMode = (mpMode == 1);
    const SDL_Rect& modeRect = touch.rect[TB_MODE];
    panelBox(ren, modeRect.x, modeRect.y, modeRect.w, modeRect.h,
             dmMode ? SDL_Color{58, 26, 30, 225}
                    : SDL_Color{22, 30, 24, 215},
             dmMode ? SDL_Color{214, 92, 82, 235}
                    : SDL_Color{108, 170, 112, 225});
    std::string modeLabel = dmMode ? "РЕЖИМ: DEATHMATCH"
                                   : "РЕЖИМ: КООПЕРАТИВ";
    if (netMode == NET_HOST) modeLabel += "   < >";
    pixfont::drawTextCentered(ren, modeRect.x + modeRect.w / 2,
                              modeRect.y + 4, modeLabel, 1,
                              dmMode ? SDL_Color{255, 176, 156, 255}
                                     : SDL_Color{186, 240, 190, 255}, false);

    panelBox(ren, 10, 38, 226, 150, SDL_Color{16, 12, 18, 175},
             SDL_Color{104, 88, 64, 190});
    pixfont::drawText(ren, 18, 42, "ИГРОКИ", 1, SDL_Color{170, 156, 132, 235}, false);

    int row = 0;
    for (const NetPlayer& p : netPlayers) {
        int y = 54 + row * 32;
        if (y > 166) break;
        if (p.local) {
            SDL_SetRenderDrawColor(ren, 62, 48, 24, 180);
            SDL_Rect hl{14, y - 3, 218, 27};
            SDL_RenderFillRect(ren, &hl);
        }
        // Компактный портрет героя: полноразмерный не помещается в
        // список из четырёх строк.
        Palette pal = avatarPalette(p.avatar);
        SDL_SetRenderDrawColor(ren, pal.coat.r, pal.coat.g, pal.coat.b, 255);
        SDL_Rect sw{18, y, 22, 22};
        SDL_RenderFillRect(ren, &sw);
        SDL_SetRenderDrawColor(ren, pal.hair.r, pal.hair.g, pal.hair.b, 255);
        SDL_Rect hair{18, y, 22, 6};
        SDL_RenderFillRect(ren, &hair);
        SDL_SetRenderDrawColor(ren, pal.skin.r, pal.skin.g, pal.skin.b, 255);
        SDL_Rect face{22, y + 6, 14, 9};
        SDL_RenderFillRect(ren, &face);
        SDL_SetRenderDrawColor(ren, pal.accent.r, pal.accent.g, pal.accent.b, 255);
        SDL_Rect stripe{18, y + 19, 22, 3};
        SDL_RenderFillRect(ren, &stripe);

        std::string label = p.name;
        if (p.host) label += "  ХОСТ";
        if (p.local) label += "  ВЫ";
        pixfont::drawText(ren, 48, y + 8, label, 1,
                          p.local ? SDL_Color{255, 232, 160, 255}
                                  : SDL_Color{214, 202, 184, 255}, false);
        ++row;
    }
    if (row == 0)
        pixfont::drawText(ren, 24, 56, "ПОКА НИКОГО", 1,
                          SDL_Color{130, 120, 110, 220}, false);

    panelBox(ren, 244, 38, 226, 150, SDL_Color{12, 10, 16, 175},
             SDL_Color{104, 88, 64, 190});
    pixfont::drawText(ren, 250, 42, "ЧАТ", 1, SDL_Color{170, 156, 132, 235}, false);
    drawLobbyChat();

    // Строка ввода сообщения.
    const SDL_Rect& chatRect = touch.rect[TB_CHAT];
    panelBox(ren, chatRect.x, chatRect.y, chatRect.w, chatRect.h,
             SDL_Color{18, 14, 22, 210},
             textEdit == 2 ? SDL_Color{255, 214, 120, 255}
                           : SDL_Color{104, 88, 64, 200});
    std::string input = chatInput;
    if (input.empty()) input = "СООБЩЕНИЕ...";
    if (textEdit == 2 && std::fmod(titleBlink, 1.0f) < 0.55f) input += "_";
    pixfont::drawText(ren, chatRect.x + 8, chatRect.y + 8,
                      pixfont::utf8Prefix(input, 44), 1,
                      chatInput.empty() ? SDL_Color{124, 114, 104, 230}
                                        : SDL_Color{246, 236, 214, 255}, false);

    auto lobbyButton = [&](int button, const char* label) {
        const SDL_Rect& r = touch.rect[button];
        bool down = touch.enabled && touch.held[button];
        panelBox(ren, r.x, r.y, r.w, r.h,
                 down ? SDL_Color{82, 62, 30, 235} : SDL_Color{24, 18, 26, 220},
                 down ? SDL_Color{255, 226, 150, 255}
                      : SDL_Color{120, 100, 68, 220});
        pixfont::drawTextCentered(ren, r.x + r.w / 2,
                                  r.y + (r.h - 7) / 2, label, 1,
                                  down ? SDL_Color{255, 240, 190, 255}
                                       : SDL_Color{214, 202, 184, 255},
                                  false);
    };
    lobbyButton(TB_SEND, "ОТПРАВИТЬ");
    if (netMode == NET_HOST) {
        lobbyButton(TB_START, "НАЧАТЬ");
        pixfont::drawTextCentered(
            ren, VIEW_W / 2, 242,
            dmMode ? "DEATHMATCH: ПЕРВЫЙ ДО 10 ФРАГОВ"
                   : "ВЫ — ХОСТ. НАЧНИТЕ, КОГДА ВСЕ ГОТОВЫ",
            1, SDL_Color{170, 196, 150, 230}, false);
    } else {
        // У клиента кнопки старта нет — только ожидание.
        const SDL_Rect& r = touch.rect[TB_START];
        panelBox(ren, r.x, r.y, r.w, r.h, SDL_Color{16, 14, 18, 170},
                 SDL_Color{84, 78, 66, 170});
        pixfont::drawTextCentered(ren, r.x + r.w / 2, r.y + (r.h - 7) / 2,
                                  "ЖДЁМ", 1, SDL_Color{140, 132, 120, 230},
                                  false);
        pixfont::drawTextCentered(
            ren, VIEW_W / 2, 242,
            dmMode ? "ЖДЁМ СТАРТА DEATHMATCH"
                   : "ЖДЁМ, КОГДА ХОСТ НАЧНЁТ ИГРУ",
            1, SDL_Color{170, 196, 150, 230}, false);
    }

    if (textEdit == 2) {
        // Клавиатура закрывает низ экрана — показываем строку ещё и сверху.
        panelBox(ren, 12, 2, VIEW_W - 24, 18, SDL_Color{22, 16, 26, 250},
                 SDL_Color{255, 214, 120, 255});
        std::string top = "СООБЩЕНИЕ: " + chatInput;
        if (std::fmod(titleBlink, 1.0f) < 0.55f) top += "_";
        pixfont::drawText(ren, 18, 7, pixfont::utf8Prefix(top, 72), 1,
                          SDL_Color{246, 236, 214, 255}, false);
    }
}

} // namespace kolek
