#include "game/game.h"
#include "core/math.h"
#include "core/physics.h"

namespace kolek {

void Game::updateMonsters(float dt)
{
    // На клиенте ИИ не работает: позиции монстров приходят от хоста в
    // снимках WORLD, здесь только сглаживание и контакт с локальным игроком.
    if (netMode == NET_CLIENT) {
        updateClientMonsters(dt);
        return;
    }

    float pcx = player.x + player.w * 0.5f;
    float pcy = player.y + player.h * 0.5f;

    // В заброшенном особняке монстры вдвое быстрее и замечают Коляна
    // на 15% дальше.
    const bool mansion = (levelIndex == 6);
    const float speedMul = mansion ? MANSION_MONSTER_SPEED_MUL : 1.0f;
    const float aggroMul = mansion ? MANSION_AGGRO_MUL : 1.0f;

    for (Monster& m : monsters) {
        if (m.dead) continue;
        if (m.hurtFlash > 0) m.hurtFlash -= dt;

        Body& b = m.b;
        float dxp = pcx - (b.x + b.w * 0.5f);
        float dyp = pcy - (b.y + b.h * 0.5f);

        if (m.type == 0) {
            updateSpider(m, dt, dxp);
            if (state == ST_PLAY && player.invuln <= 0 &&
                overlapRect(player.x + 1.0f, player.y + 3.0f,
                            player.w - 2.0f, player.h - 4.0f,
                            m.b.x + 1.0f, m.b.y + 1.0f,
                            m.b.w - 2.0f, m.b.h - 2.0f)) {
                killPlayer(DEATH_SPIDER);
                break;
            }
            continue;
        }

        if (m.type == 5) {
            // Метатель гранат не патрулирует: сидит в оконном проломе,
            // поворачивается к Коляну и бросает гранаты, когда тот рядом.
            b.vy = std::min(b.vy + GRAVITY * dt, MAX_FALL);
            b.vx = 0.0f;
            b.facing = (dxp >= 0.0f) ? 1 : -1;
            m.anim += dt * 1.6f;
            if (m.throwCd > 0.0f) m.throwCd -= dt;
            bool inRange = state == ST_PLAY && player.invuln <= 0 &&
                           std::fabs(dxp) <= GRENADIER_RANGE * aggroMul &&
                           std::fabs(dyp) <= 240.0f * aggroMul;
            if (inRange && m.throwCd <= 0.0f) {
                throwWindowGrenade(b);
                m.throwCd = GRENADIER_CD;
                m.anim += 2.5f;
            }
            moveY(lvl, b, b.vy * dt);
            if (state == ST_PLAY && player.invuln <= 0 &&
                overlapRect(player.x + 1.0f, player.y + 3.0f,
                            player.w - 2.0f, player.h - 4.0f,
                            b.x + 1.0f, b.y + 1.0f,
                            b.w - 2.0f, b.h - 2.0f)) {
                killPlayer(DEATH_BAT);
                break;
            }
            continue;
        }

        if (m.type == 4) {
            // Босс не гонится за Коляном: он быстро патрулирует площадку
            // между бетонными блоками и правой стеной. Упёршись в блок,
            // разворачивается и идёт обратно, а по пути бросает гранаты.
            // На крыше особняка тот же босс в экзоскелете, но в полтора раза
            // быстрее и с более частым залпом во все четыре стороны.
            const bool roofBoss = (levelIndex == 7);
            const float bossSpeed = roofBoss ? BOSS8_SPEED : BOSS_SPEED;
            const float bossThrowCd = roofBoss ? BOSS8_THROW_CD : BOSS_THROW_CD;
            b.vy = std::min(b.vy + GRAVITY * dt, MAX_FALL);
            int bossDir = b.facing;
            m.anim += dt * 1.6f;
            b.vx = approach(b.vx, bossDir * bossSpeed, 650.0f * dt);
            moveX(lvl, b, b.vx * dt);
            moveY(lvl, b, b.vy * dt);
            if (b.blockedX) {
                b.facing = -bossDir;
                b.vx = b.facing * bossSpeed;
            }
            if (m.throwCd > 0.0f) m.throwCd -= dt;
            if (state == ST_PLAY && m.throwCd <= 0.0f) {
                if (roofBoss) throwBossGrenade4(b);
                else throwBossGrenade(b);
                m.throwCd = bossThrowCd;
            }
            if (state == ST_PLAY && player.invuln <= 0 &&
                overlapRect(player.x + 1.0f, player.y + 3.0f,
                            player.w - 2.0f, player.h - 4.0f,
                            b.x + 2.0f, b.y + 2.0f,
                            b.w - 4.0f, b.h - 4.0f)) {
                killPlayer(DEATH_BOSS);
                break;
            }
            continue;
        }

        b.vy = std::min(b.vy + GRAVITY * dt, MAX_FALL);
        if (m.throwCd > 0.0f) m.throwCd -= dt;

        int dir = b.facing;
        float targetSpeed = 0.0f;
        bool holding = false;    // браток с пистолетом стоит и целится

        if (m.type == 2) {
            // Браток с пистолетом: стреляет, когда Колян на одной с ним высоте
            // и стоит перед ним. Колян может зайти сзади — стрелок не
            // разворачивается, а продолжает свой патруль.
            bool aligned = state == ST_PLAY && player.invuln <= 0 &&
                           std::fabs(dyp) < 26.0f * aggroMul &&
                           std::fabs(dxp) < 300.0f * aggroMul;
            bool inFront = aligned && ((dxp > 0.0f) == (b.facing > 0));
            if (inFront) {
                targetSpeed = 0.0f;
                holding = true;
                m.anim += dt * 2.0f;
                if (m.throwCd <= 0.0f) {
                    // Пуля летит по прямой, но всё равно медленнее Коляна.
                    Bullet k;
                    k.dir = dir;
                    k.x = b.x + b.w * 0.5f + dir * 12.0f;
                    k.y = b.y + 9.0f;
                    k.vx = dir * BULLET_SPEED;
                    k.spin = rndf(rngState, 0.0f, 6.28f);
                    bullets.push_back(k);
                    // Не чаще одного выстрела в две секунды.
                    m.throwCd = 2.0f;
                    m.anim += 1.8f;
                    audio.play(SFX_ENEMY_SHOT, 0.30f);
                    spawnSparkle(k.x, k.y, 3, SDL_Color{255, 226, 150, 200});
                }
            } else {
                // Быстрый патруль: ровно на 10% медленнее своей пули.
                float off = b.x - m.homeX;
                if (off > 80.0f) dir = -1;
                else if (off < -80.0f) dir = 1;
                targetSpeed = PISTOL_THUG_SPEED * speedMul;
                m.anim += dt * 4.0f * speedMul;
            }
        } else {
            const bool dog = (m.type == 3);
            float chaseRadius = (dog ? CHASE_RADIUS * 1.6f : CHASE_RADIUS) *
                                aggroMul;
            bool chase = state == ST_PLAY && player.invuln <= 0 &&
                         std::fabs(dxp) <= chaseRadius &&
                         std::fabs(dyp) < (dog ? 22.0f : 30.0f) * aggroMul;
            if (chase) {
                dir = (dxp > 0.0f) ? 1 : -1;
                // Браток с битой стал на 10% быстрее прежнего зомби (56).
                targetSpeed = (dog ? 118.0f : 61.6f) * speedMul;
                m.anim += dt * (dog ? 16.0f : 7.7f) * speedMul;
            } else {
                // Патруль вокруг точки появления.
                float off = b.x - m.homeX;
                float range = dog ? 90.0f : 48.0f;
                if (off > range) dir = -1;
                else if (off < -range) dir = 1;
                targetSpeed = (dog ? 42.0f : 22.0f) * speedMul;
                m.anim += dt * (dog ? 7.0f : 3.3f) * speedMul;
            }
        }
        b.facing = dir;
        b.vx = approach(b.vx, dir * targetSpeed, 900.0f * speedMul * dt);

        int frontX = static_cast<int>(std::floor(
            (dir > 0 ? b.x + b.w + 3.0f : b.x - 3.0f) / TILE));
        int footY = static_cast<int>(std::floor((b.y + b.h + 2.0f) / TILE));
        int midY = static_cast<int>(std::floor((b.y + b.h - 2.0f) / TILE));
        bool edge = b.grounded && !lvl.solid(frontX, footY) && !lvl.stepTile(frontX, footY);
        bool wall = lvl.solid(frontX, midY);
        if ((edge || wall) && !holding) {
            b.facing = -dir;
            b.vx = b.facing * 26.0f * speedMul;
        }

        moveX(lvl, b, b.vx * dt);
        moveY(lvl, b, b.vy * dt);
        if (b.blockedX) b.vx = -b.vx;
        if (b.grounded && std::fabs(b.vx) > 4.0f) m.anim += dt * 4.0f;

        if (state == ST_PLAY && player.invuln <= 0 &&
            overlapRect(player.x + 1.0f, player.y + 3.0f, player.w - 2.0f, player.h - 4.0f,
                        m.b.x + 1.0f, m.b.y + 1.0f, m.b.w - 2.0f, m.b.h - 2.0f)) {
            killPlayer(m.type == 0 ? DEATH_SPIDER
                                   : (m.type == 1) ? DEATH_BAT
                                   : (m.type == 2) ? DEATH_BULLET
                                   : (m.type == 4) ? DEATH_BOSS
                                                   : DEATH_DOBERMAN);
            break;
        }
    }

    monsters.erase(std::remove_if(monsters.begin(), monsters.end(),
                                  [](const Monster& m) { return m.dead; }),
                   monsters.end());
}

void Game::updateClientMonsters(float dt)
{
    for (Monster& m : monsters) {
        if (m.hurtFlash > 0) m.hurtFlash -= dt;

        if (m.netX > -90000.0f) {
            float prevX = m.b.x;
            float k = clampf(dt * 14.0f, 0.0f, 1.0f);
            float dx = m.netX - m.b.x;
            float dy = m.netY - m.b.y;
            if (std::fabs(dx) > 250.0f || std::fabs(dy) > 250.0f) {
                m.b.x = m.netX;
                m.b.y = m.netY;
            } else {
                m.b.x += dx * k;
                m.b.y += dy * k;
            }
            // Скорость нужна анимации шага (drawGuy/drawSpider смотрят на vx).
            if (dt > 0.0001f)
                m.b.vx = clampf((m.b.x - prevX) / dt, -220.0f, 220.0f);
        }

        // Анимация: своего ИИ у клиента нет, поэтому шаг/ползти считаем по
        // фактической скорости, чтобы спрайты не замирали между снимками.
        float rate = (m.type == 0) ? 6.0f : (m.type == 3) ? 16.0f : 4.0f;
        m.anim += dt * ((std::fabs(m.b.vx) > 4.0f) ? rate : rate * 0.5f);

        if (state == ST_PLAY && player.invuln <= 0 &&
            overlapRect(player.x + 1.0f, player.y + 3.0f,
                        player.w - 2.0f, player.h - 4.0f,
                        m.b.x + 1.0f, m.b.y + 1.0f,
                        m.b.w - 2.0f, m.b.h - 2.0f)) {
            killPlayer(m.type == 0 ? DEATH_SPIDER
                                   : (m.type == 1) ? DEATH_BAT
                                   : (m.type == 2) ? DEATH_BULLET
                                   : (m.type == 4) ? DEATH_BOSS
                                                   : DEATH_DOBERMAN);
            break;
        }
    }
}

void Game::updateSpider(Monster& m, float dt, float dxp)
{
    Body& b = m.b;
    b.vy = 0;
    b.grounded = false;
    const bool mansion = (levelIndex == 6);
    const float speedMul = mansion ? MANSION_MONSTER_SPEED_MUL : 1.0f;
    const float aggroMul = mansion ? MANSION_AGGRO_MUL : 1.0f;

    // Есть ли между пауком и Коляном свободный проход по вертикали:
    // спускаемся только в той же комнате, а не через перекрытие.
    float top = b.y + b.h;
    bool clear = false;
    if (player.y > top + 6.0f) {
        clear = !lvl.solidRect(b.x + 7.0f, top + 1.0f, b.w - 14.0f,
                               player.y - top - 2.0f);
    }

    if (m.webState == 0) {
        // Ползём по потолку, подбираясь к Коляну.
        m.anim += dt * 6.0f * speedMul;
        bool above = state == ST_PLAY && player.invuln <= 0 && clear &&
                     std::fabs(dxp) < 24.0f * aggroMul;
        if (above) {
            m.webState = 1;
            m.webTimer = 0;
            m.webAnchorX = b.x + b.w * 0.5f;
            m.webAnchorY = b.y;
            m.webTargetY = player.y - b.h + 8.0f;
            if (m.webTargetY < b.y + 1.0f) m.webTargetY = b.y + 1.0f;
            return;
        }

        int dir = b.facing;
        if (clear && std::fabs(dxp) > 10.0f) dir = (dxp > 0.0f) ? 1 : -1;
        float speed = (clear ? 52.0f : 32.0f) * speedMul;
        float nx = b.x + dir * speed * dt;
        int ceilTX = static_cast<int>(std::floor((nx + b.w * 0.5f) / TILE));
        // Тело висит в 4 px под перекрытием: смотрим на 5 px выше, иначе
        // проверка попадает уже в пустую клетку и паук дёргается на месте.
        int ceilTY = static_cast<int>(std::floor((b.y - 5.0f) / TILE));
        int frontX = static_cast<int>(std::floor(
            (dir > 0 ? nx + b.w + 1.0f : nx - 1.0f) / TILE));
        int bodyTY = static_cast<int>(std::floor((b.y + b.h * 0.5f) / TILE));
        if (!lvl.solid(ceilTX, ceilTY) || lvl.solid(frontX, bodyTY)) {
            b.facing = -dir;
        } else {
            b.facing = dir;
            b.x = nx;
        }
    } else if (m.webState == 1) {
        // Спуск на паутине прямо над Коляном.
        m.webTimer += dt;
        b.y += 115.0f * speedMul * dt;
        b.x = m.webAnchorX - b.w * 0.5f;
        if (b.y >= m.webTargetY) {
            b.y = m.webTargetY;
            m.webState = 2;
            m.webTimer = 0;
        }
    } else if (m.webState == 2) {
        // Повис, покачался — и обратно на потолок.
        m.webTimer += dt;
        b.x = m.webAnchorX - b.w * 0.5f +
              std::sin(m.webTimer * 7.0f) * 2.0f;
        if (m.webTimer > 0.7f) {
            m.webState = 3;
            m.webTimer = 0;
        }
    } else {
        b.y -= 135.0f * speedMul * dt;
        b.x = m.webAnchorX - b.w * 0.5f;
        if (b.y <= m.ceilingY) {
            b.y = m.ceilingY;
            m.webState = 0;
            b.facing = (dxp > 0.0f) ? 1 : -1;
        }
    }
}

void Game::updateBullets(float dt)
{
    if (netMode == NET_CLIENT) {
        // Пули ведёт хост; клиент дорисовывает их движение между снимками
        // и проверяет попадание только в своего игрока.
        for (Bullet& k : bullets) {
            k.x += k.vx * dt;
            k.spin += dt * 13.0f;
            if (state == ST_PLAY && player.invuln <= 0 &&
                overlapRect(k.x - 3.0f, k.y - 2.5f, 6.0f, 5.0f,
                            player.x, player.y, player.w, player.h)) {
                killPlayer(DEATH_BULLET);
                return;
            }
        }
        return;
    }

    std::vector<Bullet> keep;
    keep.reserve(bullets.size());
    for (Bullet& k : bullets) {
        k.x += k.vx * dt;
        k.spin += dt * 13.0f;

        // Пуля врезается в стену (или ступень) — искры и вон.
        if (lvl.solidRect(k.x - 2.0f, k.y - 1.0f, 4.0f, 2.0f) ||
            lvl.stepRect(k.x - 2.0f, k.y - 1.0f, 4.0f, 2.0f)) {
            audio.play(SFX_HIT, 0.18f);
            spawnSparkle(k.x, k.y, 5, SDL_Color{222, 205, 168, 220});
            continue;
        }

        if (state == ST_PLAY && player.invuln <= 0 &&
            overlapRect(k.x - 3.0f, k.y - 2.5f, 6.0f, 5.0f,
                        player.x, player.y, player.w, player.h)) {
            killPlayer(DEATH_BULLET);   // сама пуля и остальные снимаются смертью
            return;
        }

        keep.push_back(k);
    }
    bullets.swap(keep);
}

void Game::throwBossGrenade(const Body& b)
{
    Grenade g;
    g.x = b.x + b.w * 0.5f;
    g.y = b.y + b.h * 0.32f;
    float dx = (player.x + player.w * 0.5f) - g.x;
    g.vx = clampf(dx * 1.10f, -340.0f, 340.0f);
    g.vy = -210.0f;
    g.fuse = 1.6f;
    grenades.push_back(g);
    audio.play(SFX_THROW, 0.35f);
    spawnSparkle(g.x, g.y, 4, SDL_Color{255, 180, 90, 255});
}

void Game::throwBossGrenade4(const Body& b)
{
    // Финальный гигант швыряет гранаты крестом: влево, вправо, вверх и
    // вниз под ноги. Верхняя граната взрывается в воздухе над ареной,
    // поэтому площадки тоже не безопасны.
    const float ox = b.x + b.w * 0.5f;
    const float oy = b.y + b.h * 0.32f;
    struct Shot { float vx, vy, fuse; };
    const Shot shots[4] = {
        {-260.0f, -170.0f, 1.50f},   // влево
        { 260.0f, -170.0f, 1.50f},   // вправо
        {   0.0f, -360.0f, 0.85f},   // вверх, воздушный взрыв
        {   0.0f,   30.0f, 1.20f},   // вниз, под ноги
    };
    for (const Shot& s : shots) {
        Grenade g;
        g.x = ox;
        g.y = oy;
        g.vx = s.vx;
        g.vy = s.vy;
        g.fuse = s.fuse;
        grenades.push_back(g);
    }
    audio.play(SFX_THROW, 0.45f);
    spawnSparkle(ox, oy, 10, SDL_Color{255, 180, 90, 255});
}

void Game::throwWindowGrenade(const Body& b)
{
    // Граната летит по крутой дуге к ногам Коляна. Время подбираем так,
    // чтобы с подоконника она не уходила в перекрытие верхнего этажа.
    Grenade g;
    g.x = b.x + b.w * 0.5f;
    g.y = b.y + 8.0f;
    float tx = player.x + player.w * 0.5f;
    float ty = player.y + player.h - 2.0f;
    const float flight = 0.85f;
    g.vx = (tx - g.x) / flight;
    g.vy = (ty - g.y - 0.5f * 700.0f * flight * flight) / flight;
    g.vx = clampf(g.vx, -340.0f, 340.0f);
    g.vy = clampf(g.vy, -420.0f, 80.0f);
    g.fuse = flight + 0.25f;
    grenades.push_back(g);
    audio.play(SFX_THROW, 0.35f);
    spawnSparkle(g.x, g.y, 4, SDL_Color{255, 180, 90, 255});
}

void Game::explodeGrenade(const Grenade& g)
{
    shake = std::max(shake, 0.55f);
    hurtFlash = std::max(hurtFlash, 0.35f);
    audio.play(SFX_EXPLOSION, 1.0f);
    spawnSparkle(g.x, g.y, 26, SDL_Color{255, 176, 70, 255});
    spawnSparkle(g.x, g.y, 14, SDL_Color{255, 226, 150, 255});
    spawnSparkle(g.x, g.y, 10, SDL_Color{70, 66, 62, 210});
    addLight(g.x, g.y, 62.0f, SDL_Color{255, 170, 70, 255}, 40.0f);

    if (state != ST_PLAY || player.invuln > 0) return;
    float px = player.x + player.w * 0.5f;
    float py = player.y + player.h * 0.5f;
    float dx = px - g.x;
    float dy = py - g.y;
    if (dx * dx + dy * dy <= BOSS_BLAST_R * BOSS_BLAST_R)
        killPlayer(DEATH_GRENADE);
}

void Game::updateGrenades(float dt)
{
    if (netMode == NET_CLIENT) {
        // Гранаты приходят из снимка и дальше летят локально: так взрыв
        // и урон локальному игроку не ждут следующего пакета.
        for (Grenade& g : grenades) {
            if (g.exploded) continue;
            g.fuse -= dt;
            g.spin += dt * 9.0f;
            g.vy = std::min(g.vy + 700.0f * dt, 520.0f);
            g.x += g.vx * dt;
            g.y += g.vy * dt;
            if (g.fuse <= 0.0f) {
                g.exploded = true;
                explodeGrenade(g);
            }
        }
        grenades.erase(std::remove_if(grenades.begin(), grenades.end(),
                                      [](const Grenade& g) { return g.exploded; }),
                       grenades.end());
        return;
    }

    for (Grenade& g : grenades) {
        if (g.exploded) continue;
        g.fuse -= dt;
        g.spin += dt * 9.0f;
        g.vy = std::min(g.vy + 700.0f * dt, 520.0f);
        g.x += g.vx * dt;
        g.y += g.vy * dt;

        // Стены, пол и бетонные блоки останавливают гранату; тонкие
        // платформы S она пролетает насквозь (они односторонние).
        bool hit = lvl.solidRect(g.x - 2.0f, g.y - 2.0f, 4.0f, 4.0f);
        if (g.x < 4.0f || g.x > lvl.w * 16.0f - 4.0f) hit = true;
        if (g.y > lvl.h * 16.0f) hit = true;
        if (g.fuse <= 0.0f || hit) {
            g.exploded = true;
            explodeGrenade(g);
        }
    }
    grenades.erase(std::remove_if(grenades.begin(), grenades.end(),
                                  [](const Grenade& g) { return g.exploded; }),
                   grenades.end());
}

} // namespace kolek
