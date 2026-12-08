#include "game/game.h"
#include "net/net.h"
#include "net/net_protocol.h"
#include "core/math.h"
#include "data/levels.h"
#include "rendering/font.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace kolek {

using namespace netproto;

namespace {

std::string fixed1(float value)
{
    return std::to_string(static_cast<int>(std::lround(value * 10.0f)));
}

std::string systemSender()
{
    return "СИСТЕМА";
}

} // namespace

Game::Palette Game::avatarPalette(int avatar) const
{
    switch ((avatar % AVATAR_COUNT + AVATAR_COUNT) % AVATAR_COUNT) {
        case 1:
            return Palette{
                SDL_Color{158, 54, 50, 255}, SDL_Color{112, 34, 36, 255},
                SDL_Color{58, 54, 72, 255},  SDL_Color{32, 26, 28, 255},
                SDL_Color{238, 190, 150, 255}, SDL_Color{28, 22, 22, 255},
                SDL_Color{226, 196, 96, 255}, SDL_Color{24, 18, 24, 255}
            };
        case 2:
            return Palette{
                SDL_Color{54, 112, 68, 255}, SDL_Color{34, 78, 48, 255},
                SDL_Color{44, 44, 52, 255},  SDL_Color{30, 26, 28, 255},
                SDL_Color{224, 172, 132, 255}, SDL_Color{82, 48, 28, 255},
                SDL_Color{210, 210, 190, 255}, SDL_Color{20, 18, 20, 255}
            };
        case 3:
            return Palette{
                SDL_Color{212, 172, 62, 255}, SDL_Color{162, 126, 42, 255},
                SDL_Color{52, 58, 70, 255},  SDL_Color{30, 30, 34, 255},
                SDL_Color{240, 200, 160, 255}, SDL_Color{122, 62, 32, 255},
                SDL_Color{92, 152, 192, 255}, SDL_Color{20, 18, 20, 255}
            };
        case 4:
            return Palette{
                SDL_Color{112, 72, 152, 255}, SDL_Color{78, 48, 112, 255},
                SDL_Color{40, 36, 52, 255},  SDL_Color{28, 24, 30, 255},
                SDL_Color{200, 148, 110, 255}, SDL_Color{24, 20, 20, 255},
                SDL_Color{232, 152, 92, 255}, SDL_Color{20, 16, 18, 255}
            };
        case 5:
            return Palette{
                SDL_Color{220, 216, 206, 255}, SDL_Color{168, 164, 156, 255},
                SDL_Color{60, 58, 64, 255},  SDL_Color{30, 28, 32, 255},
                SDL_Color{238, 190, 150, 255}, SDL_Color{176, 170, 154, 255},
                SDL_Color{190, 52, 62, 255}, SDL_Color{24, 20, 24, 255}
            };
        default:
            return Palette{
                SDL_Color{52, 84, 148, 255}, SDL_Color{36, 58, 108, 255},
                SDL_Color{44, 40, 54, 255},  SDL_Color{32, 25, 27, 255},
                SDL_Color{238, 190, 150, 255}, SDL_Color{70, 44, 32, 255},
                SDL_Color{190, 58, 62, 255}, SDL_Color{24, 18, 24, 255}
            };
    }
}

void Game::netSendHost(const std::string& msg)
{
    if (netMode == NET_CLIENT && !netHostEndpoint.empty())
        netSend(netHostEndpoint, msg);
}

void Game::netBroadcast(const std::string& msg)
{
    if (netMode == NET_HOST) netSendAll(msg);
}

NetPlayer* Game::mpPlayerByEndpoint(const std::string& endpoint)
{
    for (NetPlayer& p : netPlayers)
        if (!p.endpoint.empty() && p.endpoint == endpoint) return &p;
    return nullptr;
}

NetPlayer* Game::mpPlayerById(int id)
{
    for (NetPlayer& p : netPlayers)
        if (p.id == id) return &p;
    return nullptr;
}

void Game::mpAddChat(const std::string& sender, const std::string& text)
{
    if (text.empty()) return;
    ChatLine line;
    line.sender = sender.empty() ? systemSender() : sender;
    line.text = text;
    line.age = 0;
    netChat.push_back(line);
    if (netChat.size() > 60)
        netChat.erase(netChat.begin(), netChat.begin() + 30);
}

void Game::mpBeginHost()
{
    if (!netSupported()) {
        netStatus = "СЕТЬ ДОСТУПНА ТОЛЬКО НА ANDROID";
        return;
    }
    if (!netHasPermissions()) {
        netRequestPermissions();
        netPendingAction = 1;
        netStatus = "РАЗРЕШИТЕ ПОИСК УСТРОЙСТВ РЯДОМ";
        return;
    }
    if (netMode != NET_OFF) return;

    netPendingAction = 0;
    netMode = NET_HOST;
    netLocalId = 1;
    netHostId = 1;
    netGame = false;
    mpMode = 0;
    netConnecting = false;
    netHostEndpoint.clear();
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    NetPlayer me;
    me.id = 1;
    me.name = playerName;
    me.avatar = avatarIndex;
    me.host = true;
    me.local = true;
    netPlayers.push_back(me);
    netStatus = "СОЗДАЁМ ЛОББИ...";
    mpAddChat(systemSender(), "ЛОББИ СОЗДАЁТСЯ");
    state = ST_LOBBY;
    netStartHost(playerName);
}

void Game::mpBeginJoin()
{
    if (!netSupported()) {
        netStatus = "СЕТЬ ДОСТУПНА ТОЛЬКО НА ANDROID";
        return;
    }
    if (!netHasPermissions()) {
        netRequestPermissions();
        netPendingAction = 2;
        netStatus = "РАЗРЕШИТЕ ПОИСК УСТРОЙСТВ РЯДОМ";
        return;
    }
    if (netMode == NET_CLIENT && !netHostEndpoint.empty()) return;
    if (netMode == NET_HOST) return;

    netPendingAction = 0;
    netMode = NET_CLIENT;
    netLocalId = 0;
    netHostId = 0;
    netGame = false;
    netConnecting = false;
    netHostEndpoint.clear();
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    netStatus = "ИЩЕМ ЛОББИ...";
    netStartDiscovery();
}

void Game::mpLeaveLobby(bool toTitle)
{
    if (netMode == NET_HOST)
        netBroadcast("BYE");
    netStop();
    netMode = NET_OFF;
    netLocalId = 0;
    netHostId = 0;
    netGame = false;
    mpMode = 0;
    netConnecting = false;
    netPendingAction = 0;
    netHostEndpoint.clear();
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    chatInput.clear();
    mpEndTextEdit();
    netStatus.clear();
    if (toTitle) {
        state = ST_TITLE;
        menuIndex = 0;
    } else {
        state = ST_MULTIPLAYER;
    }
}

void Game::mpCancelToMenu()
{
    netStop();
    netMode = NET_OFF;
    netLocalId = 0;
    netHostId = 0;
    netGame = false;
    mpMode = 0;
    netConnecting = false;
    netPendingAction = 0;
    netHostEndpoint.clear();
    netPlayers.clear();
    netRemotes.clear();
    chatInput.clear();
    mpEndTextEdit();
    state = ST_MULTIPLAYER;
}

void Game::mpBroadcastLobby()
{
    if (netMode != NET_HOST) return;
    // Все игроки помещаются в одно поле через ';' — '|' остаётся
    // разделителем команд протокола.
    std::string list;
    for (const NetPlayer& p : netPlayers) {
        if (!list.empty()) list += ";";
        list += std::to_string(p.id);
        list += ",";
        list += escape(p.name);
        list += ",";
        list += std::to_string(p.avatar);
        list += ",";
        list += p.host ? "1" : "0";
    }
    netBroadcast("LOBBY|" + list + "|" + std::to_string(mpMode));
}

void Game::mpApplyLobby(const std::string& field, int mode)
{
    std::vector<NetPlayer> players;
    for (const std::string& item : split(field, ';')) {
        if (item.empty()) continue;
        std::vector<std::string> parts = split(item, ',');
        if (parts.size() < 4) continue;
        NetPlayer p;
        p.id = toInt(parts[0]);
        p.name = unescape(parts[1]);
        p.avatar = toInt(parts[2]) % AVATAR_COUNT;
        p.host = toInt(parts[3]) != 0;
        p.local = (p.id == netLocalId);
        // Фраги и здоровье не теряются, если лобби обновится во время матча.
        if (NetPlayer* old = mpPlayerById(p.id)) {
            p.frags = old->frags;
            p.hp = old->hp;
            p.respawnTimer = old->respawnTimer;
        }
        if (p.host) netHostId = p.id;
        players.push_back(p);
    }
    netPlayers.swap(players);
    if (mode >= 0) mpMode = (mode != 0) ? 1 : 0;
    mpRefreshRemotes();
}

void Game::mpRefreshRemotes()
{
    std::vector<RemotePlayer> next;
    int slot = 0;
    for (const NetPlayer& p : netPlayers) {
        if (p.local) continue;
        RemotePlayer rp;
        bool found = false;
        for (const RemotePlayer& old : netRemotes) {
            if (old.id == p.id) {
                rp = old;
                found = true;
                break;
            }
        }
        if (!found) {
            rp.id = p.id;
            rp.body.w = 10;
            rp.body.h = PLAYER_H;
            rp.body.x = lvl.spawnPX + 14.0f + slot * 13.0f;
            rp.body.y = lvl.spawnPY;
            rp.body.facing = 1;
            rp.targetX = rp.body.x;
            rp.targetY = rp.body.y;
        }
        rp.name = p.name;
        rp.avatar = p.avatar;
        next.push_back(rp);
        ++slot;
    }
    netRemotes.swap(next);
}

void Game::mpSpawnRemotes()
{
    netRemotes.clear();
    int slot = 0;
    for (const NetPlayer& p : netPlayers) {
        if (p.local) continue;
        RemotePlayer rp;
        rp.id = p.id;
        rp.name = p.name;
        rp.avatar = p.avatar;
        rp.body.w = 10;
        rp.body.h = PLAYER_H;
        rp.body.x = lvl.spawnPX + 14.0f + slot * 13.0f;
        rp.body.y = lvl.spawnPY;
        rp.body.facing = 1;
        rp.body.airJumps = 1;
        rp.targetX = rp.body.x;
        rp.targetY = rp.body.y;
        netRemotes.push_back(rp);
        ++slot;
    }
}

float Game::mpDmSpawnX(int id) const
{
    // На крыше много места: раскидываем точки возрождения по всей арене,
    // чтобы никто не появлялся вплотную к сопернику.
    int slot = 0;
    for (const NetPlayer& p : netPlayers) {
        if (p.id == id) break;
        ++slot;
    }
    int count = std::max(1, static_cast<int>(netPlayers.size()));
    float x = lvl.w * TILE * (slot + 0.5f) / count - 5.0f;
    // Не ставим игрока в твёрдый блок: сдвигаем вправо до свободного места.
    for (int i = 0; i < 40 && lvl.solidRect(x, lvl.spawnPY, 10.0f, 10.0f); ++i)
        x += 8.0f;
    return x;
}

void Game::mpToggleMode()
{
    if (netMode != NET_HOST || netGame) return;
    mpMode = (mpMode == 0) ? 1 : 0;
    mpBroadcastLobby();
    mpAddChat(systemSender(), mpMode == 1 ? "РЕЖИМ: DEATHMATCH"
                                          : "РЕЖИМ: КООПЕРАТИВ");
}

void Game::mpStartCoop(uint32_t seed, int level, int mode)
{
    mpMode = (mode != 0) ? 1 : 0;
    netSeed = seed;
    rngState = seed;
    netWorldTimer = 0;
    netSendTimer = 0;
    dmScoreTimer = 0;
    levelIndex = std::max(0, std::min(level, LEVEL_COUNT - 1));
    kills = 0;
    score = 0;
    lives = START_LIVES;
    nextLifeScore = LIFE_BONUS_SCORE;
    deathTimer = 0;
    resetWorld(levelIndex);

    if (mpMode == 1) {
        // Арена DEATHMATCH: только геометрия уровня, без монстров,
        // наград, чемоданов и двери.
        monsters.clear();
        cups.clear();
        jewelry.clear();
        suitcases.clear();
        bullets.clear();
        grenades.clear();
        bossDefeated = false;
        dmHp = DM_HP;
        dmArmor = DM_ARMOR_HITS;
        dmFrags = 0;
        dmWeapon = 0;
        dmAmmo[0] = MAG_SIZE;
        dmAmmo[1] = DM_RIFLE_MAG;
        mag = MAG_SIZE;
        reloading = false;
        reloadTimer = 0;
        shootCd = 0;
        dmRespawn = 0;
        dmWinnerId = 0;
        for (NetPlayer& p : netPlayers) {
            p.frags = 0;
            p.hp = DM_HP;
            p.armor = DM_ARMOR_HITS;
            p.respawnTimer = 0;
        }
    }

    mpSpawnRemotes();

    if (mpMode == 1) {
        // Разводим игроков по всей крыше, чтобы никто не стартовал рядом.
        for (const NetPlayer& p : netPlayers) {
            float x = mpDmSpawnX(p.id);
            if (p.local) {
                player.x = x;
                player.y = lvl.spawnPY;
                player.vx = player.vy = 0;
            } else {
                for (RemotePlayer& rp : netRemotes) {
                    if (rp.id != p.id) continue;
                    rp.body.x = rp.targetX = x;
                    rp.body.y = rp.targetY = lvl.spawnPY;
                    rp.body.vx = rp.body.vy = 0;
                    rp.hp = DM_HP;
                    rp.armor = DM_ARMOR_HITS;
                    rp.frags = 0;
                    break;
                }
            }
        }
        mpDmBroadcastScore();
    }

    state = ST_PLAY;
    jumpEdge = false;
    prevSpacePressed = false;
    mpAddChat(systemSender(), mpMode == 1 ? "DEATHMATCH НАЧАЛСЯ"
                                          : "ИГРА НАЧАЛАСЬ");
}

void Game::mpStartGame()
{
    if (netMode != NET_HOST || netGame) return;
    if (mpMode == 1 && netPlayers.size() < 2) {
        mpAddChat(systemSender(), "ДЛЯ DEATHMATCH НУЖЕН ВТОРОЙ ИГРОК");
        netStatus = "ПРИГЛАСИТЕ СОПЕРНИКА";
        return;
    }
    uint32_t seed = SDL_GetTicks() ^ (rngState * 2246822519u);
    netGame = true;
    netStatus.clear();
    netStopAdvertising();
    // DEATHMATCH проходит на крыше особняка: ночное небо, ровный пол
    // и площадки-зигзаги, по которым удобно кружить вокруг соперников.
    int level = (mpMode == 1) ? 7 : 0;
    netBroadcast("START|" + std::to_string(level) + "|" +
                 std::to_string(seed) + "|" + std::to_string(mpMode));
    mpStartCoop(seed, level, mpMode);
}

void Game::mpDmDrawTracers(float ox, float oy, float ang, int weapon)
{
    const bool rifle = (weapon == 1);
    const int rays = rifle ? 1 : PELLET_COUNT;
    for (int i = 0; i < rays; ++i) {
        float a;
        if (rifle) {
            a = ang + rndf(rngState, -DM_RIFLE_SPREAD, DM_RIFLE_SPREAD);
        } else {
            float fan = (i - (PELLET_COUNT - 1) * 0.5f) * SHOT_SPREAD;
            a = ang + fan + rndf(rngState, -0.006f, 0.006f);
        }
        float dx = std::cos(a);
        float dy = std::sin(a);
        float ex = ox + dx * SHOT_RANGE;
        float ey = oy + dy * SHOT_RANGE;
        for (float t = 0.0f; t <= SHOT_RANGE; t += 2.5f) {
            float px = ox + dx * t;
            float py = oy + dy * t;
            if (lvl.solidRect(px - 1.0f, py - 1.0f, 2.0f, 2.0f)) {
                ex = px;
                ey = py;
                break;
            }
        }
        Tracer tr;
        tr.x0 = ox;
        tr.y0 = oy;
        tr.x1 = ex;
        tr.y1 = ey;
        tr.life = tr.maxLife = rifle ? 0.12f : 0.2f;
        tr.color = rifle ? SDL_Color{255, 238, 180, 255}
                         : SDL_Color{255, 226, 150, 255};
        tracers.push_back(tr);
    }
}

void Game::mpDmApplyHit(int targetId, int shooterId, int hp, bool dead,
                        float hx, float hy, int armor)
{
    (void)shooterId;
    if (mpMode != 1) return;
    int ar = std::max(0, armor);
    if (NetPlayer* p = mpPlayerById(targetId)) {
        p->hp = std::max(0, hp);
        p->armor = ar;
        if (dead) p->respawnTimer = DM_RESPAWN_TIME;
    }
    if (targetId == netLocalId) {
        dmHp = std::max(0, hp);
        dmArmor = ar;
        if (dead) {
            dmRespawn = DM_RESPAWN_TIME;
            player.vx = player.vy = 0;
            shake = std::max(shake, 0.8f);
        }
        hurtFlash = std::max(hurtFlash, 0.9f);
        shake = std::max(shake, 0.35f);
    } else {
        for (RemotePlayer& rp : netRemotes) {
            if (rp.id != targetId) continue;
            rp.hp = std::max(0, hp);
            rp.armor = ar;
            if (dead) rp.body.vx = 0;
            break;
        }
    }
    spawnSparkle(hx, hy, 10, SDL_Color{196, 44, 52, 255});
    for (int i = 0; i < 4; ++i) {
        Particle par;
        par.x = hx;
        par.y = hy;
        par.vx = rndf(rngState, -50.0f, 50.0f);
        par.vy = rndf(rngState, -60.0f, -10.0f);
        par.life = par.maxLife = rndf(rngState, 0.25f, 0.5f);
        par.size = 2;
        par.grav = 300;
        par.color = SDL_Color{170, 26, 34, 255};
        parts.push_back(par);
    }
}

void Game::mpDmHostFire(int shooterId, float ox, float oy, float ang, int facing,
                        int weapon)
{
    (void)facing;
    if (netMode != NET_HOST || !netGame || mpMode != 1 || state != ST_PLAY)
        return;

    const bool rifle = (weapon == 1);
    struct Target {
        int id;
        float x, y, w, h;
    };
    std::vector<Target> targets;
    for (const NetPlayer& p : netPlayers) {
        if (p.id == shooterId || p.hp <= 0) continue;
        if (p.id == netLocalId) {
            targets.push_back(Target{p.id, player.x, player.y,
                                     player.w, player.h});
        } else {
            for (const RemotePlayer& rp : netRemotes) {
                if (rp.id != p.id) continue;
                targets.push_back(Target{rp.id, rp.body.x, rp.body.y,
                                         rp.body.w, rp.body.h});
                break;
            }
        }
    }

    std::vector<int> dmg(targets.size(), 0);
    std::vector<int> hits(targets.size(), 0);
    std::vector<float> hitX(targets.size(), 0.0f);
    std::vector<float> hitY(targets.size(), 0.0f);
    const int rays = rifle ? 1 : PELLET_COUNT;
    for (int i = 0; i < rays; ++i) {
        float a;
        if (rifle) {
            a = ang + rndf(rngState, -DM_RIFLE_SPREAD, DM_RIFLE_SPREAD);
        } else {
            float fan = (i - (PELLET_COUNT - 1) * 0.5f) * SHOT_SPREAD;
            a = ang + fan + rndf(rngState, -0.006f, 0.006f);
        }
        float dx = std::cos(a);
        float dy = std::sin(a);
        for (float t = 0.0f; t <= SHOT_RANGE; t += 2.5f) {
            float px = ox + dx * t;
            float py = oy + dy * t;
            if (lvl.solidRect(px - 1.0f, py - 1.0f, 2.0f, 2.0f)) break;
            int hit = -1;
            for (int j = 0; j < static_cast<int>(targets.size()); ++j) {
                const Target& tg = targets[j];
                if (px >= tg.x && px <= tg.x + tg.w &&
                    py >= tg.y && py <= tg.y + tg.h) {
                    hit = j;
                    break;
                }
            }
            if (hit >= 0) {
                dmg[hit] += rifle ? DM_RIFLE_DMG : DM_PELLET_DMG;
                ++hits[hit];
                hitX[hit] = px;
                hitY[hit] = py;
                break;
            }
        }
    }

    bool changed = false;
    bool matchOver = false;
    const int perHit = rifle ? DM_RIFLE_DMG : DM_PELLET_DMG;
    for (int j = 0; j < static_cast<int>(targets.size()); ++j) {
        if (hits[j] <= 0) continue;
        NetPlayer* victim = mpPlayerById(targets[j].id);
        if (!victim) continue;
        // Бронежилет гасит попадания: каждое списывает одну единицу
        // прочности и полностью убирает урон этого попадания.
        int absorbed = std::min(hits[j], victim->armor);
        victim->armor -= absorbed;
        int damage = dmg[j] - absorbed * perHit;
        if (damage > 0) victim->hp -= damage;
        bool dead = victim->hp <= 0;
        if (dead) {
            victim->hp = 0;
            victim->respawnTimer = DM_RESPAWN_TIME;
            if (NetPlayer* killer = mpPlayerById(shooterId)) {
                ++killer->frags;
                if (killer->id == netLocalId) dmFrags = killer->frags;
                if (killer->frags >= DM_FRAG_LIMIT) {
                    dmWinnerId = killer->id;
                    matchOver = true;
                }
            }
        }
        changed = true;
        std::string msg = "DMHIT|" + std::to_string(victim->id) + "|" +
                          std::to_string(shooterId) + "|" +
                          std::to_string(victim->hp) + "|" +
                          (dead ? "1" : "0") + "|" +
                          fixed1(hitX[j]) + "|" + fixed1(hitY[j]) + "|" +
                          std::to_string(victim->armor);
        netBroadcast(msg);
        mpDmApplyHit(victim->id, shooterId, victim->hp, dead,
                     hitX[j], hitY[j], victim->armor);
    }

    // Хост рисует свои трассеры в fireShot(); чужие выстрелы нужно
    // показать здесь.
    if (shooterId != netLocalId) mpDmDrawTracers(ox, oy, ang, weapon);
    if (changed) mpDmBroadcastScore();

    if (matchOver) {
        netBroadcast("DMWIN|" + std::to_string(dmWinnerId));
        state = ST_WIN;
        winDelay = 0;
        spawnConfetti();
    }
}

void Game::mpDmBroadcastScore()
{
    if (netMode != NET_HOST || mpMode != 1) return;
    std::string list;
    for (const NetPlayer& p : netPlayers) {
        if (!list.empty()) list += ";";
        list += std::to_string(p.id) + "," + std::to_string(p.frags) + "," +
                std::to_string(p.hp) + "," + std::to_string(p.armor);
    }
    if (list.empty()) list = "-";
    netBroadcast("DMSCORE|" + list);
}

void Game::mpDmApplyScore(const std::string& list)
{
    if (list.empty() || list == "-") return;
    for (const std::string& item : split(list, ';')) {
        std::vector<std::string> p = split(item, ',');
        if (p.size() < 3) continue;
        int id = toInt(p[0]);
        int ar = p.size() > 3 ? toInt(p[3]) : 0;
        if (NetPlayer* np = mpPlayerById(id)) {
            np->frags = toInt(p[1]);
            np->hp = toInt(p[2]);
            np->armor = ar;
        }
        if (id == netLocalId) {
            dmFrags = toInt(p[1]);
            dmHp = toInt(p[2]);
            dmArmor = ar;
        }
        for (RemotePlayer& rp : netRemotes) {
            if (rp.id != id) continue;
            rp.frags = toInt(p[1]);
            rp.hp = toInt(p[2]);
            rp.armor = ar;
            break;
        }
    }
}

void Game::mpDmRespawn(int id, float x, float y, int hp, int armor)
{
    int ar = std::max(0, armor);
    if (NetPlayer* p = mpPlayerById(id)) {
        p->hp = hp;
        p->armor = ar;
        p->respawnTimer = 0;
    }
    if (id == netLocalId) {
        dmHp = hp;
        dmArmor = ar;
        dmRespawn = 0;
        // Возрождение выдаёт полный комплект: броня и оба магазина.
        dmAmmo[0] = MAG_SIZE;
        dmAmmo[1] = DM_RIFLE_MAG;
        mag = (dmWeapon == 1) ? DM_RIFLE_MAG : MAG_SIZE;
        reloading = false;
        reloadTimer = 0;
        standStill = 0;
        player.x = x;
        player.y = y;
        player.vx = player.vy = 0;
        player.grounded = true;
        player.facing = (x < lvl.w * TILE * 0.5f) ? 1 : -1;
        snapCamera();
    } else {
        for (RemotePlayer& rp : netRemotes) {
            if (rp.id != id) continue;
            rp.hp = hp;
            rp.armor = ar;
            rp.body.x = rp.targetX = x;
            rp.body.y = rp.targetY = y;
            rp.body.vx = rp.body.vy = 0;
            break;
        }
    }
    spawnSparkle(x + 5.0f, y + 8.0f, 16, SDL_Color{255, 220, 130, 255});
}

void Game::updateDeathmatch(float dt, const Input& in)
{
    // В DEATHMATCH S — смена оружия, поэтому она не опускает прицел.
    // Прицел вниз остаётся на ↓ и экранной кнопке.
    Input playIn = in;
    if (in.sHeld) {
        playIn.down = false;
        playIn.lookDown = false;
    }
    if (in.weaponSwitch) dmSwitchWeapon();

    if (netMode == NET_HOST) {
        for (NetPlayer& p : netPlayers) {
            if (p.hp > 0 || p.respawnTimer <= 0) continue;
            p.respawnTimer -= dt;
            if (p.respawnTimer > 0) continue;
            p.respawnTimer = 0;
            float x = mpDmSpawnX(p.id);
            float y = lvl.spawnPY;
            netBroadcast("DMRESPAWN|" + std::to_string(p.id) + "|" +
                         fixed1(x) + "|" + fixed1(y) + "|" +
                         std::to_string(DM_HP) + "|" +
                         std::to_string(DM_ARMOR_HITS));
            mpDmRespawn(p.id, x, y, DM_HP, DM_ARMOR_HITS);
        }
        dmScoreTimer -= dt;
        if (dmScoreTimer <= 0.0f) {
            dmScoreTimer = 0.5f;
            mpDmBroadcastScore();
        }
    } else {
        dmRespawn = std::max(0.0f, dmRespawn - dt);
    }

    if (dmHp > 0) {
        updatePlayer(dt, playIn);
        updateWeapon(dt, playIn);
    }
    updateCamera(dt);
}

void Game::dmSwitchWeapon()
{
    if (!netGame || mpMode != 1 || dmHp <= 0) return;
    dmAmmo[dmWeapon] = mag;
    reloading = false;
    reloadTimer = 0;
    standStill = 0;
    dmWeapon = (dmWeapon == 0) ? 1 : 0;
    mag = dmAmmo[dmWeapon];
    shootCd = std::max(shootCd, 0.18f);
    spawnSparkle(player.x + player.w * 0.5f, player.y + 10.0f, 6,
                 SDL_Color{200, 220, 255, 255});
}

void Game::mpSendChat()
{
    std::string text = chatInput;
    if (text.empty()) {
        mpEndTextEdit();
        return;
    }
    mpAddChat(playerName, text);
    if (netMode == NET_HOST) {
        netBroadcast("CHAT|" + std::to_string(netLocalId) + "|" + escape(text));
    } else if (netMode == NET_CLIENT) {
        netSendHost("CHAT|" + escape(text));
    }
    chatInput.clear();
    mpEndTextEdit();
}

void Game::mpSendPosition()
{
    if (netMode == NET_OFF) return;
    std::string body =
        std::to_string(levelIndex) + "|" +
        fixed1(player.x) + "|" + fixed1(player.y) + "|" +
        std::to_string(player.facing) + "|" +
        std::to_string(player.lookY) + "|" +
        (player.grounded ? "1" : "0") + "|" +
        (player.climbing ? "1" : "0") + "|" +
        std::to_string(static_cast<int>(player.anim));
    if (netMode == NET_HOST)
        netBroadcast("POS|" + std::to_string(netLocalId) + "|" + body);
    else
        netSendHost("POS|" + body);
}

void Game::mpSendShot()
{
    if (netMode == NET_OFF) return;
    if (netMode == NET_HOST)
        netBroadcast("SHOT|" + std::to_string(netLocalId));
    else
        netSendHost("SHOT");
}

void Game::mpSendCup(int index)
{
    if (netMode == NET_OFF) return;
    std::string msg = "CUP|" + std::to_string(levelIndex) + "|" +
                      std::to_string(index);
    if (netMode == NET_HOST) netBroadcast(msg);
    else netSendHost(msg);
}

void Game::mpTakeRemoteCup(int index)
{
    if (index < 0 || index >= static_cast<int>(cups.size())) return;
    if (cups[index].taken) return;
    takeCup(index, false);
}

void Game::mpSendFire(float ox, float oy, float aimAng, int facing, int weapon)
{
    if (netMode == NET_OFF || !netGame) return;
    const int wpn = (weapon == 1) ? 1 : 0;
    std::string msg = "FIRE|" + std::to_string(levelIndex) + "|" +
                      fixed1(ox) + "|" + fixed1(oy) + "|" +
                      std::to_string(static_cast<int>(std::lround(aimAng * 1000.0f))) +
                      "|" + std::to_string(facing >= 0 ? 1 : -1);
    if (mpMode == 1) msg += "|" + std::to_string(wpn);
    if (netMode == NET_HOST) {
        if (mpMode == 1) {
            netBroadcast("DMFIRE|" + std::to_string(netLocalId) + "|" +
                         std::to_string(levelIndex) + "|" + fixed1(ox) + "|" +
                         fixed1(oy) + "|" +
                         std::to_string(static_cast<int>(std::lround(aimAng * 1000.0f))) +
                         "|" + std::to_string(facing >= 0 ? 1 : -1) + "|" +
                         std::to_string(wpn));
        } else {
            netBroadcast(msg);
        }
    } else {
        netSendHost(msg);
    }
}

void Game::mpApplyRemoteFire(int id, float ox, float oy, float aimAng, int facing)
{
    (void)id;
    if (state != ST_PLAY) return;
    // Тот же веер дроби, что и у локального выстрела: клиент прислал
    // только точку дула и направление, разброс считает хост.
    for (int i = 0; i < PELLET_COUNT; ++i) {
        float fan = (i - (PELLET_COUNT - 1) * 0.5f) * SHOT_SPREAD;
        float ang = aimAng + fan + rndf(rngState, -0.006f, 0.006f);
        float dx = std::cos(ang);
        float dy = std::sin(ang);
        Monster* hit = nullptr;
        float ex = ox + dx * SHOT_RANGE;
        float ey = oy + dy * SHOT_RANGE;
        for (float t = 0.0f; t <= SHOT_RANGE; t += 2.5f) {
            float px = ox + dx * t;
            float py = oy + dy * t;
            if (lvl.solidRect(px - 1.0f, py - 1.0f, 2.0f, 2.0f)) {
                ex = px;
                ey = py;
                break;
            }
            for (Monster& m : monsters) {
                if (m.dead) continue;
                if (px > m.b.x && px < m.b.x + m.b.w &&
                    py > m.b.y && py < m.b.y + m.b.h) {
                    hit = &m;
                    ex = px;
                    ey = py;
                    break;
                }
            }
            if (hit) break;
        }
        if (hit) damageMonster(*hit, 1, static_cast<float>(facing));

        Tracer tr;
        tr.x0 = ox;
        tr.y0 = oy;
        tr.x1 = ex;
        tr.y1 = ey;
        tr.life = tr.maxLife = rndf(rngState, 0.18f, 0.24f);
        tr.color = SDL_Color{255, 226, 150, 255};
        tracers.push_back(tr);
    }
}

void Game::mpSendJewel(int index)
{
    if (netMode == NET_OFF || !netGame) return;
    std::string msg = "JEWEL|" + std::to_string(levelIndex) + "|" +
                      std::to_string(index);
    if (netMode == NET_HOST) netBroadcast(msg);
    else netSendHost(msg);
}

void Game::mpApplyRemoteJewel(int index)
{
    if (index < 0 || index >= static_cast<int>(jewelry.size())) return;
    Jewel& jw = jewelry[index];
    if (jw.taken) return;
    jw.taken = true;
    if (jw.type == 5) {
        // Чемодан не даёт очков: у него отдельная сцена.
        spawnSparkle(jw.x + 5.0f, jw.y + 5.0f, 18,
                     SDL_Color{150, 220, 130, 255});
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
}

std::string Game::mpBuildWorld()
{
    // Кубки и украшения передаются битовыми строками: индексы в векторах
    // стабильны (взятую вещь не удаляем, а только помечаем), поэтому
    // маска надёжно совпадает у хоста и клиентов.
    std::string cupBits;
    for (const CupItem& c : cups) cupBits += c.taken ? '1' : '0';
    if (cupBits.empty()) cupBits = "-";

    std::string jewelBits;
    for (const Jewel& jw : jewelry) jewelBits += jw.taken ? '1' : '0';
    if (jewelBits.empty()) jewelBits = "-";

    std::string mons;
    for (const Monster& m : monsters) {
        if (m.dead) continue;
        if (!mons.empty()) mons += ";";
        mons += std::to_string(m.netId) + "," + std::to_string(m.type) + "," +
                fixed1(m.b.x) + "," + fixed1(m.b.y) + "," +
                fixed1(m.b.w) + "," + fixed1(m.b.h) + "," +
                fixed1(m.b.vx) + "," + std::to_string(m.b.facing) + "," +
                std::to_string(static_cast<int>(m.anim)) + "," +
                std::to_string(m.hp) + "," + std::to_string(m.maxHp) + "," +
                std::to_string(m.webState) + "," +
                fixed1(m.webAnchorX) + "," + fixed1(m.webAnchorY) + "," +
                std::to_string(static_cast<int>(std::lround(m.hurtFlash * 1000.0f))) + "," +
                std::to_string(static_cast<int>(std::lround(m.throwCd * 100.0f))) + "," +
                (m.lexa ? "1" : "0");
    }

    std::string bul;
    for (const Bullet& k : bullets) {
        if (!bul.empty()) bul += ";";
        bul += fixed1(k.x) + "," + fixed1(k.y) + "," + fixed1(k.vx) + "," +
               std::to_string(k.dir) + "," +
               std::to_string(static_cast<int>(k.spin * 10.0f));
    }

    std::string gren;
    for (const Grenade& g : grenades) {
        if (g.exploded) continue;
        if (!gren.empty()) gren += ";";
        gren += fixed1(g.x) + "," + fixed1(g.y) + "," +
                fixed1(g.vx) + "," + fixed1(g.vy) + "," +
                std::to_string(static_cast<int>(std::lround(g.fuse * 100.0f))) + "," +
                std::to_string(static_cast<int>(g.spin * 10.0f));
    }

    return "WORLD|" + std::to_string(levelIndex) + "|" +
           std::to_string(score) + "|" + std::to_string(kills) + "|" +
           std::to_string(cupsGot) + "|" + (bossDefeated ? "1" : "0") + "|" +
           cupBits + "|" + jewelBits + "|" + mons + "|" + bul + "|" + gren + "|" +
           std::to_string(roofStage);
}

void Game::mpSendWorld()
{
    if (netMode != NET_HOST || !netGame || state != ST_PLAY) return;
    netBroadcast(mpBuildWorld());
}

void Game::mpApplyWorld(const std::string& data)
{
    if (netMode != NET_CLIENT || !netGame || state != ST_PLAY) return;
    std::vector<std::string> f = split(data, '|');
    if (f.size() < 12) return;
    if (toInt(f[1], -1) != levelIndex) return;
    if (levelIndex == 7) roofStage = toInt(f[11], roofStage);

    // Запоминаем, где стоял босс: если в этом снимке он погиб, из него
    // нужно рассыпать бриллианты, как это сделал хост.
    const bool bossWasDefeated = bossDefeated;
    float bossDropX = 0.0f, bossDropFeet = 0.0f;
    float exoDropX = 0.0f, exoDropFeet = 0.0f;
    for (const Monster& m : monsters) {
        if (m.type != 4) continue;
        bossDropX = m.b.x + m.b.w * 0.5f;
        bossDropFeet = m.b.y + m.b.h;
        if (!m.lexa) {
            exoDropX = m.b.x + m.b.w * 0.5f;
            exoDropFeet = m.b.y + m.b.h;
        }
    }

    // На крыше бриллианты выпадают из экзоскелета (первый этап), а не из
    // Лёхи. Хост рассыпал их, когда его список украшений вырос до пяти, —
    // повторяем это у последней известной позиции машины.
    if (levelIndex == 7 && roofStage == 1 &&
        static_cast<int>(f[7].size()) >= DIAMOND_DROPS) {
        bool hasDiamonds = false;
        for (const Jewel& jw : jewelry)
            if (jw.type == 3) hasDiamonds = true;
        if (!hasDiamonds) {
            float dropX = (exoDropX > 0.0f) ? exoDropX : lvl.w * 8.0f;
            float dropFeet = exoDropFeet;
            if (dropFeet <= 0.0f) {
                int tx = lvl.w / 2, fy = 0;
                while (fy < lvl.h && !lvl.solid(tx, fy)) ++fy;
                dropFeet = (fy < lvl.h) ? fy * 16.0f
                                        : (lvl.h - 2) * 16.0f;
            }
            spawnBossLoot(dropX, dropFeet, 3);
        }
    }

    // Из Лёхи выпадают пять бриллиантов, семь украшений и чемодан. Хост
    // рассыпал их, когда его список украшений вырос до 18 (5 бриллиантов
    // экзоскелета + 13 наград Лёхи), — повторяем у последней известной
    // позиции Лёхи.
    if (levelIndex == 7 && roofStage >= 4 &&
        static_cast<int>(f[7].size()) >=
            DIAMOND_DROPS * 2 + LEXA_JEWELS + 1) {
        bool hasCase = false;
        for (const Jewel& jw : jewelry)
            if (jw.type == 5) hasCase = true;
        if (!hasCase) {
            float dropX = (bossDropX > 0.0f) ? bossDropX : lvl.w * 8.0f;
            float dropFeet = bossDropFeet;
            if (dropFeet <= 0.0f) {
                int tx = lvl.w / 2, fy = 0;
                while (fy < lvl.h && !lvl.solid(tx, fy)) ++fy;
                dropFeet = (fy < lvl.h) ? fy * 16.0f
                                        : (lvl.h - 2) * 16.0f;
            }
            spawnLexaLoot(dropX, dropFeet);
        }
    }

    // Счёт и чашки только растут, поэтому берём максимум: так локальные
    // предсказания клиента не «отыгрывают» назад, когда придёт хост-снимок.
    // Кубки применяем до счёта: takeCup сам добавляет очки за найденный кубок.
    if (f[6] != "-") {
        for (int i = 0; i < static_cast<int>(cups.size()) && i < static_cast<int>(f[6].size()); ++i)
            if (f[6][i] == '1' && !cups[i].taken) takeCup(i, false);
    }
    if (f[7] != "-") {
        for (int i = 0; i < static_cast<int>(jewelry.size()) && i < static_cast<int>(f[7].size()); ++i)
            if (f[7][i] == '1') jewelry[i].taken = true;
    }

    score = std::max(score, toInt(f[2]));
    kills = std::max(kills, toInt(f[3]));
    if (toInt(f[5]) != 0) bossDefeated = true;

    // Клиент не убивает босса сам: когда хост сообщил о победе, рассыпаем
    // те же награды у последней известной позиции босса. На парковке это
    // пять золотых слитков. Бриллианты выпадают только на крыше, из
    // экзоскелета, и обрабатываются отдельно выше.
    if (levelIndex == 3 && !bossWasDefeated && bossDefeated) {
        bool hasLoot = false;
        for (const Jewel& jw : jewelry)
            if (jw.type == 4) hasLoot = true;
        if (!hasLoot) {
            if (bossDropFeet <= 0.0f) {
                int tx = lvl.w / 2, fy = 0;
                while (fy < lvl.h && !lvl.solid(tx, fy)) ++fy;
                bossDropFeet = (fy < lvl.h) ? fy * 16.0f : (lvl.h - 2) * 16.0f;
            }
            float dropX = (bossDropX > 0.0f) ? bossDropX : lvl.w * 8.0f;
            spawnBossLoot(dropX, bossDropFeet, 4);
        }
    }

    // Монстры: сопоставляем по типу и близости, чтобы сохранить плавную
    // интерполяцию и не терять эффекты попаданий.
    std::vector<Monster> incoming;
    for (const std::string& entry : split(f[8], ';')) {
        if (entry.empty()) continue;
        std::vector<std::string> p = split(entry, ',');
        if (p.size() < 17) continue;
        Monster m;
        m.netId = toInt(p[0]);
        m.type = toInt(p[1]);
        m.b.w = toInt(p[4]) / 10.0f;
        m.b.h = toInt(p[5]) / 10.0f;
        m.b.vx = toInt(p[6]) / 10.0f;
        m.b.facing = toInt(p[7], 1) >= 0 ? 1 : -1;
        m.anim = static_cast<float>(toInt(p[8]));
        m.hp = toInt(p[9], 1);
        m.maxHp = toInt(p[10], m.hp);
        m.webState = toInt(p[11]);
        m.webAnchorX = toInt(p[12]) / 10.0f;
        m.webAnchorY = toInt(p[13]) / 10.0f;
        m.hurtFlash = toInt(p[14]) / 1000.0f;
        m.throwCd = toInt(p[15]) / 100.0f;
        m.lexa = (toInt(p[16]) != 0);
        m.netX = toInt(p[2]) / 10.0f;
        m.netY = toInt(p[3]) / 10.0f;
        m.b.x = m.netX;
        m.b.y = m.netY;
        incoming.push_back(m);
    }

    std::vector<char> used(monsters.size(), 0);
    std::vector<Monster> next;
    next.reserve(incoming.size());
    for (Monster& inc : incoming) {
        // Сначала ищем по стабильному сетевому id, при первом снимке —
        // по типу и близости, чтобы не терять интерполяцию.
        int best = -1;
        for (int i = 0; i < static_cast<int>(monsters.size()); ++i) {
            if (used[i] || monsters[i].type != inc.type) continue;
            if (monsters[i].netId == inc.netId) {
                best = i;
                break;
            }
        }
        if (best < 0) {
            float bestD = 48.0f * 48.0f;
            for (int i = 0; i < static_cast<int>(monsters.size()); ++i) {
                if (used[i] || monsters[i].type != inc.type) continue;
                float dx = monsters[i].b.x - inc.netX;
                float dy = monsters[i].b.y - inc.netY;
                float d = dx * dx + dy * dy;
                if (d < bestD) {
                    bestD = d;
                    best = i;
                }
            }
        }
        if (best >= 0) {
            used[best] = 1;
            inc.b.x = monsters[best].b.x;
            inc.b.y = monsters[best].b.y;
            // Анимацию ведём локально, чтобы шаг не дёргался на 15 Гц.
            inc.anim = monsters[best].anim;
        }
        next.push_back(inc);
    }
    // Пропавший монстр — убит хостом: брызги и очки в точке гибели.
    for (int i = 0; i < static_cast<int>(monsters.size()); ++i) {
        if (used[i] || monsters[i].type == 4) continue;
        Monster& m = monsters[i];
        spawnSparkle(m.b.x + m.b.w * 0.5f, m.b.y + m.b.h * 0.5f, 14,
                     SDL_Color{150, 40, 45, 255});
    }
    monsters.swap(next);

    // Пули и гранаты полностью ведомы хостом; клиент лишь дорисовывает
    // движение между снимками.
    bullets.clear();
    for (const std::string& entry : split(f[9], ';')) {
        if (entry.empty()) continue;
        std::vector<std::string> p = split(entry, ',');
        if (p.size() < 5) continue;
        Bullet k;
        k.x = toInt(p[0]) / 10.0f;
        k.y = toInt(p[1]) / 10.0f;
        k.vx = toInt(p[2]) / 10.0f;
        k.dir = toInt(p[3], 1) >= 0 ? 1 : -1;
        k.spin = toInt(p[4]) / 10.0f;
        bullets.push_back(k);
    }

    grenades.clear();
    for (const std::string& entry : split(f[10], ';')) {
        if (entry.empty()) continue;
        std::vector<std::string> p = split(entry, ',');
        if (p.size() < 6) continue;
        Grenade g;
        g.x = toInt(p[0]) / 10.0f;
        g.y = toInt(p[1]) / 10.0f;
        g.vx = toInt(p[2]) / 10.0f;
        g.vy = toInt(p[3]) / 10.0f;
        g.fuse = toInt(p[4]) / 100.0f;
        g.spin = toInt(p[5]) / 10.0f;
        if (g.fuse <= 0.02f) continue;   // уже рванула на хосте
        grenades.push_back(g);
    }
}


void Game::mpPlayerDisconnected(const std::string& endpoint)
{
    NetPlayer* p = mpPlayerByEndpoint(endpoint);
    if (!p) return;
    std::string name = p->name;
    int id = p->id;
    netPlayers.erase(std::remove_if(netPlayers.begin(), netPlayers.end(),
                                    [&](const NetPlayer& q) { return q.id == id; }),
                     netPlayers.end());
    mpRefreshRemotes();
    mpAddChat(systemSender(), name + " ВЫШЕЛ");
    if (netMode == NET_HOST) {
        mpBroadcastLobby();
        if (netGame) netBroadcast("LEFT|" + std::to_string(id));
        // В DEATHMATCH уход последнего соперника завершает матч.
        if (netGame && mpMode == 1 && netPlayers.size() == 1 &&
            dmWinnerId == 0) {
            dmWinnerId = netPlayers[0].id;
            netBroadcast("DMWIN|" + std::to_string(dmWinnerId));
            state = ST_WIN;
            winDelay = 0;
            spawnConfetti();
        }
    }
}

void Game::mpBeginNameEdit()
{
    if (state != ST_MULTIPLAYER) return;
    textEdit = 1;
    mpFocus = 0;
    netStatus = "ВВЕДИТЕ ИМЯ";
    SDL_StartTextInput();
}

void Game::mpBeginChatEdit()
{
    if (state != ST_LOBBY) return;
    textEdit = 2;
    chatInput.clear();
    netStatus = "ВВЕДИТЕ СООБЩЕНИЕ";
    SDL_StartTextInput();
}

void Game::mpEndTextEdit()
{
    if (textEdit) {
        textEdit = 0;
        SDL_StopTextInput();
    }
}

void Game::mpAppendText(const char* text)
{
    if (!text || !textEdit) return;
    std::string input(text);
    std::string& target = (textEdit == 1) ? playerName : chatInput;
    int limit = (textEdit == 1) ? 12 : 80;

    size_t i = 0;
    while (i < input.size()) {
        size_t start = i;
        uint32_t cp = pixfont::nextCodepoint(input, i);
        if (cp < 32 || cp == 127) continue;
        if (pixfont::utf8Length(target) >= limit) break;
        uint32_t norm = pixfont::normalize(cp);
        if (!pixfont::findGlyph(norm)) continue;
        target.append(input, start, i - start);
    }
}

bool Game::mpTextKey(SDL_Scancode sc)
{
    if (!textEdit) return false;
    if (sc == SDL_SCANCODE_BACKSPACE) {
        std::string& target = (textEdit == 1) ? playerName : chatInput;
        if (!target.empty()) {
            size_t i = target.size() - 1;
            while (i > 0 && (static_cast<unsigned char>(target[i]) & 0xC0) == 0x80)
                --i;
            target.erase(i);
        }
        return true;
    }
    if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
        if (textEdit == 2) {
            mpSendChat();
        } else {
            if (playerName.empty()) playerName = "КОЛЯН";
            mpEndTextEdit();
            netStatus.clear();
        }
        return true;
    }
    if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK) {
        if (textEdit == 2) chatInput.clear();
        mpEndTextEdit();
        netStatus.clear();
        return true;
    }
    // Пока открыта клавиатура, остальные клавиши не должны управлять меню.
    return true;
}

void Game::updateNetwork(float dt)
{
    if (dt < 0) dt = 0;
    for (ChatLine& line : netChat) line.age += dt;
    for (RemotePlayer& rp : netRemotes) {
        float k = clampf(dt * 13.0f, 0.0f, 1.0f);
        float dx = rp.targetX - rp.body.x;
        float dy = rp.targetY - rp.body.y;
        float prevX = rp.body.x;
        if (std::fabs(dx) > 400.0f || std::fabs(dy) > 400.0f) {
            rp.body.x = rp.targetX;
            rp.body.y = rp.targetY;
        } else {
            rp.body.x += dx * k;
            rp.body.y += dy * k;
        }
        // Скорость нужна анимации шага: drawGuy смотрит на b.vx.
        if (dt > 0.0001f)
            rp.body.vx = clampf((rp.body.x - prevX) / dt,
                                -RUN_SPEED * 2.0f, RUN_SPEED * 2.0f);
        if (rp.muzzle > 0) rp.muzzle = std::max(0.0f, rp.muzzle - dt);
    }

    if (!netSupported()) return;

    std::vector<NetEvent> events = netPoll();
    for (const NetEvent& ev : events) handleNetEvent(ev);

    netSendTimer -= dt;
    if (netGame && netSendTimer <= 0.0f) {
        netSendTimer = 0.08f;
        mpSendPosition();
    }
    if (netGame && netMode == NET_HOST) {
        netWorldTimer -= dt;
        if (netWorldTimer <= 0.0f) {
            // 15 Гц: мир (монстры, пули, гранаты, кубки) полностью
            // ведёт хост, клиенты плавно догоняют позиции между снимками.
            netWorldTimer = 0.066f;
            mpSendWorld();
        }
    }
}

void Game::handleNetEvent(const NetEvent& ev)
{
    // Разрешения запрашиваются ещё до создания лобби, когда netMode == NET_OFF,
    // поэтому эти события обрабатываем до общей проверки.
    if (ev.type == NET_EV_PERMISSIONS_GRANTED) {
        int action = netPendingAction;
        netPendingAction = 0;
        if (action != 0 && state == ST_MULTIPLAYER) {
            if (action == 1) mpBeginHost();
            else mpBeginJoin();
        }
        return;
    }
    if (ev.type == NET_EV_ERROR && netMode == NET_OFF) {
        netPendingAction = 0;
        if (state == ST_MULTIPLAYER)
            netStatus = ev.data.empty() ? "ОШИБКА СЕТИ" : ev.data;
        return;
    }

    // События, пришедшие после закрытия лобби, уже никого не касаются.
    if (netMode == NET_OFF) return;

    switch (ev.type) {
        case NET_EV_HOST_STARTED:
            if (netMode == NET_HOST) {
                netStatus = "ЛОББИ ГОТОВО. ЖДЁМ ИГРОКОВ";
                mpAddChat(systemSender(), "ЛОББИ СОЗДАНО");
            }
            return;
        case NET_EV_DISCOVERY_STARTED:
            if (netMode == NET_CLIENT)
                netStatus = "ИЩЕМ ЛОББИ...";
            return;
        case NET_EV_FOUND:
            if (netMode == NET_CLIENT && netHostEndpoint.empty() && !netConnecting) {
                netConnecting = true;
                netStatus = "НАЙДЕНО ЛОББИ, ПОДКЛЮЧАЕМСЯ...";
                netConnect(ev.endpoint);
            }
            return;
        case NET_EV_LOST:
            if (netMode == NET_CLIENT && !netConnecting &&
                netHostEndpoint.empty())
                netStatus = "ИЩЕМ ЛОББИ...";
            return;
        case NET_EV_CONNECTED:
            if (netMode == NET_HOST) {
                netStatus = "ИГРОК ПОДКЛЮЧАЕТСЯ...";
            } else if (netMode == NET_CLIENT) {
                if (!netHostEndpoint.empty() &&
                    netHostEndpoint != ev.endpoint) return;
                netConnecting = false;
                netHostEndpoint = ev.endpoint;
                netStopDiscovery();
                netStatus = "ПОДКЛЮЧЕНО. ЖДЁМ ЛОББИ...";
                netSendHost("HELLO|" + escape(playerName) + "|" +
                            std::to_string(avatarIndex));
            }
            return;
        case NET_EV_DISCONNECTED:
            if (netMode == NET_CLIENT) {
                if (!netHostEndpoint.empty() &&
                    ev.endpoint == netHostEndpoint) {
                    mpCancelToMenu();
                    netStatus = "ХОСТ ОТКЛЮЧИЛСЯ";
                } else if (netHostEndpoint.empty()) {
                    // Подключение не удалось: снова ищем лобби.
                    netConnecting = false;
                    netStatus = "ИЩЕМ ЛОББИ...";
                    if (state == ST_MULTIPLAYER) netStartDiscovery();
                }
            } else if (netMode == NET_HOST) {
                mpPlayerDisconnected(ev.endpoint);
            }
            return;
        case NET_EV_ERROR:
            if (netGame) {
                mpAddChat(systemSender(), ev.data.empty() ? "ОШИБКА СЕТИ" : ev.data);
            } else {
                netStop();
                netMode = NET_OFF;
                netLocalId = 0;
                netHostId = 0;
                netConnecting = false;
                netHostEndpoint.clear();
                netPlayers.clear();
                netRemotes.clear();
                netStatus = ev.data.empty() ? "ОШИБКА СЕТИ" : ev.data;
                state = ST_MULTIPLAYER;
            }
            return;
        case NET_EV_PAYLOAD:
            break;
        default:
            return;
    }

    std::vector<std::string> f = split(ev.data, '|');
    if (f.empty()) return;
    const std::string& kind = f[0];

    auto applyPosition = [&](int id, size_t base) {
        if (id == netLocalId) return;
        if (f.size() < base + 8) return;
        int level = toInt(f[base]);
        if (level != levelIndex) return;
        RemotePlayer* rp = nullptr;
        for (RemotePlayer& r : netRemotes)
            if (r.id == id) rp = &r;
        if (!rp) return;
        rp->targetX = toInt(f[base + 1]) / 10.0f;
        rp->targetY = toInt(f[base + 2]) / 10.0f;
        rp->body.facing = toInt(f[base + 3], 1) >= 0 ? 1 : -1;
        rp->body.lookY = std::max(-1, std::min(1, toInt(f[base + 4])));
        rp->body.grounded = toInt(f[base + 5]) != 0;
        rp->body.climbing = toInt(f[base + 6]) != 0;
        rp->body.anim = static_cast<float>(toInt(f[base + 7]));
    };

    if (kind == "HELLO" && netMode == NET_HOST) {
        if (f.size() < 3) return;
        // После старта новые игроки уже не успевают на уровень.
        if (netGame) {
            // Не рвём соединение сразу: клиент должен успеть получить BYE
            // и вернуться в сетевое меню, а не просто потерять хост.
            netSend(ev.endpoint, "BYE");
            return;
        }
        std::string name = unescape(f[1]);
        int avatar = toInt(f[2]) % AVATAR_COUNT;
        if (name.empty()) name = "ИГРОК";
        NetPlayer* existing = mpPlayerByEndpoint(ev.endpoint);
        if (existing) {
            existing->name = name;
            existing->avatar = avatar;
        } else {
            if (static_cast<int>(netPlayers.size()) >= NET_MAX_PLAYERS) {
                // FULL отправляем и оставляем соединение: клиент сам
                // закроет его, получив сообщение.
                netSend(ev.endpoint, "FULL");
                return;
            }
            int id = 1;
            while (mpPlayerById(id)) ++id;
            NetPlayer p;
            p.id = id;
            p.name = name;
            p.avatar = avatar;
            p.host = false;
            p.local = false;
            p.endpoint = ev.endpoint;
            netPlayers.push_back(p);
            netSend(ev.endpoint, "WELCOME|" + std::to_string(id) + "|" +
                                 std::to_string(netHostId));
        }
        mpRefreshRemotes();
        mpBroadcastLobby();
        mpAddChat(systemSender(), name + " ПОДКЛЮЧИЛСЯ");
        netStatus = "ЛОББИ ГОТОВО. ЖДЁМ ИГРОКОВ";
        return;
    }

    if (kind == "WELCOME" && netMode == NET_CLIENT) {
        if (f.size() < 3) return;
        netLocalId = toInt(f[1]);
        netHostId = toInt(f[2], 1);
        // LOBBY может прийти раньше WELCOME: пересчитываем, кто здесь
        // локальный, чтобы не рисовать копию самого себя.
        for (NetPlayer& p : netPlayers) p.local = (p.id == netLocalId);
        mpRefreshRemotes();
        return;
    }

    if (kind == "LOBBY" && netMode == NET_CLIENT) {
        if (f.size() < 2) return;
        mpApplyLobby(f[1], f.size() > 2 ? toInt(f[2]) : 0);
        if (!netGame) {
            state = ST_LOBBY;
            netStatus = "ВЫ В ЛОББИ";
        }
        return;
    }

    if (kind == "CHAT") {
        if (netMode == NET_HOST) {
            // Клиент присылает CHAT|text, хост добавляет id отправителя.
            if (f.size() < 2) return;
            NetPlayer* p = mpPlayerByEndpoint(ev.endpoint);
            if (!p) return;
            std::string text = unescape(f[1]);
            mpAddChat(p->name, text);
            netBroadcast("CHAT|" + std::to_string(p->id) + "|" + escape(text));
        } else {
            if (f.size() < 3) return;
            int senderId = toInt(f[1]);
            if (senderId == netLocalId) return;
            NetPlayer* p = mpPlayerById(senderId);
            mpAddChat(p ? p->name : "ИГРОК", unescape(f[2]));
        }
        return;
    }

    if (kind == "START" && netMode == NET_CLIENT) {
        if (f.size() < 3 || netGame) return;
        int level = toInt(f[1]);
        uint32_t seed = toU32(f[2]);
        int mode = f.size() > 3 ? toInt(f[3]) : 0;
        netGame = true;
        mpStartCoop(seed, level, mode);
        return;
    }

    if (kind == "POS") {
        if (netMode == NET_HOST) {
            NetPlayer* p = mpPlayerByEndpoint(ev.endpoint);
            if (!p) return;
            applyPosition(p->id, 1);
            std::string relay = "POS|" + std::to_string(p->id);
            for (size_t i = 1; i < f.size(); ++i) {
                relay += "|";
                relay += f[i];
            }
            netBroadcast(relay);
        } else {
            if (f.size() < 2) return;
            applyPosition(toInt(f[1]), 2);
        }
        return;
    }

    if (kind == "CUP") {
        if (f.size() < 3) return;
        int level = toInt(f[1]);
        int index = toInt(f[2]);
        if (level == levelIndex) mpTakeRemoteCup(index);
        if (netMode == NET_HOST) netBroadcast(ev.data);
        return;
    }

    if (kind == "DOOR" && netMode == NET_HOST) {
        if (f.size() < 2) return;
        int level = toInt(f[1]);
        if (level != levelIndex || state != ST_PLAY) return;
        if ((levelIndex == 3 || levelIndex == 7) && !bossDefeated) return;
        if (cupsGot < static_cast<int>(cups.size())) return;
        advanceLevel();
        return;
    }

    if (kind == "ADVANCE" && netMode == NET_CLIENT) {
        if (f.size() < 3) return;
        int next = toInt(f[1]);
        uint32_t seed = toU32(f[2]);
        if (next < 0 || next >= LEVEL_COUNT) return;
        if (next != levelIndex + 1) return;
        if (state == ST_SLIDE || state == ST_WIN) return;
        rngState = seed;
        netSeed = seed;
        beginSlides(next);
        return;
    }

    if (kind == "WIN" && netMode == NET_CLIENT) {
        state = ST_WIN;
        winDelay = 0;
        spawnConfetti();
        return;
    }

    if (kind == "LEFT" && netMode == NET_CLIENT) {
        if (f.size() < 2) return;
        int id = toInt(f[1]);
        NetPlayer* p = mpPlayerById(id);
        std::string name = p ? p->name : "ИГРОК";
        netPlayers.erase(std::remove_if(netPlayers.begin(), netPlayers.end(),
                                        [&](const NetPlayer& q) { return q.id == id; }),
                         netPlayers.end());
        mpRefreshRemotes();
        mpAddChat(systemSender(), name + " ВЫШЕЛ");
        return;
    }

    if (kind == "SHOT") {
        if (netMode == NET_HOST) {
            NetPlayer* p = mpPlayerByEndpoint(ev.endpoint);
            if (!p) return;
            netBroadcast("SHOT|" + std::to_string(p->id));
        } else {
            if (f.size() < 2) return;
            int id = toInt(f[1]);
            for (RemotePlayer& rp : netRemotes)
                if (rp.id == id) rp.muzzle = 0.10f;
        }
        return;
    }

    if (kind == "FIRE") {
        if (f.size() < 6) return;
        if (toInt(f[1], -1) != levelIndex) return;
        float ox = toInt(f[2]) / 10.0f;
        float oy = toInt(f[3]) / 10.0f;
        float ang = toInt(f[4]) / 1000.0f;
        int facing = toInt(f[5], 1) >= 0 ? 1 : -1;
        int weapon = f.size() > 6 ? toInt(f[6]) : 0;
        if (netMode == NET_HOST) {
            if (!netGame) return;
            NetPlayer* p = mpPlayerByEndpoint(ev.endpoint);
            if (!p) return;
            if (mpMode == 1) {
                // Пересылаем выстрел остальным и считаем попадания по игрокам.
                std::string relay = "DMFIRE|" + std::to_string(p->id);
                for (size_t i = 1; i < f.size(); ++i) {
                    relay += "|";
                    relay += f[i];
                }
                netBroadcast(relay);
                mpDmHostFire(p->id, ox, oy, ang, facing, weapon);
            } else {
                mpApplyRemoteFire(p->id, ox, oy, ang, facing);
            }
        } else {
            // Выстрел хоста: только визуальные трассеры, урон считает хост.
            mpDmDrawTracers(ox, oy, ang, weapon);
        }
        return;
    }

    if (kind == "DMFIRE" && netMode == NET_CLIENT) {
        // Чужой выстрел в DEATHMATCH: свой уже нарисован локально.
        if (f.size() < 7) return;
        int id = toInt(f[1]);
        if (id == netLocalId) return;
        if (toInt(f[2], -1) != levelIndex) return;
        float ox = toInt(f[3]) / 10.0f;
        float oy = toInt(f[4]) / 10.0f;
        float ang = toInt(f[5]) / 1000.0f;
        int weapon = f.size() > 7 ? toInt(f[7]) : 0;
        mpDmDrawTracers(ox, oy, ang, weapon);
        for (RemotePlayer& rp : netRemotes) {
            if (rp.id == id) {
                rp.muzzle = (weapon == 1) ? 0.05f : 0.10f;
                break;
            }
        }
        return;
    }

    if (kind == "DMHIT") {
        if (f.size() < 7 || mpMode != 1) return;
        int armor = f.size() > 7 ? toInt(f[7]) : 0;
        mpDmApplyHit(toInt(f[1]), toInt(f[2]), toInt(f[3]),
                     toInt(f[4]) != 0, toInt(f[5]) / 10.0f,
                     toInt(f[6]) / 10.0f, armor);
        if (netMode == NET_HOST) netBroadcast(ev.data);
        return;
    }

    if (kind == "DMSCORE" && netMode == NET_CLIENT) {
        if (f.size() < 2) return;
        mpDmApplyScore(f[1]);
        return;
    }

    if (kind == "DMRESPAWN") {
        if (f.size() < 5) return;
        int armor = f.size() > 5 ? toInt(f[5]) : DM_ARMOR_HITS;
        mpDmRespawn(toInt(f[1]), toInt(f[2]) / 10.0f, toInt(f[3]) / 10.0f,
                    toInt(f[4], DM_HP), armor);
        if (netMode == NET_HOST) netBroadcast(ev.data);
        return;
    }

    if (kind == "DMWIN" && netMode == NET_CLIENT) {
        if (f.size() < 2) return;
        dmWinnerId = toInt(f[1]);
        state = ST_WIN;
        winDelay = 0;
        spawnConfetti();
        return;
    }

    if (kind == "JEWEL" && netMode == NET_HOST) {
        if (!netGame || f.size() < 3) return;
        NetPlayer* p = mpPlayerByEndpoint(ev.endpoint);
        if (!p) return;
        if (toInt(f[1], -1) != levelIndex) return;
        mpApplyRemoteJewel(toInt(f[2]));
        return;
    }

    if (kind == "WORLD" && netMode == NET_CLIENT) {
        mpApplyWorld(ev.data);
        return;
    }

    if (kind == "FULL" && netMode == NET_CLIENT) {
        mpCancelToMenu();
        netStatus = "ЛОББИ ЗАПОЛНЕНО";
        return;
    }

    if (kind == "BYE" && netMode == NET_CLIENT) {
        mpCancelToMenu();
        netStatus = "ХОСТ ЗАКРЫЛ ЛОББИ";
        return;
    }
}

} // namespace kolek
