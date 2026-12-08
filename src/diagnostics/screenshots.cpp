#include "game/game.h"

namespace kolek {

void Game::screenshot(const char* path)
{
    int ow = 0, oh = 0;
    SDL_GetRendererOutputSize(ren, &ow, &oh);
    if (ow <= 0 || oh <= 0) return;
    std::vector<uint32_t> px(static_cast<size_t>(ow) * oh, 0);
    if (SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888,
                             px.data(), ow * 4) != 0) {
        return;
    }
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom(
        px.data(), ow, oh, 32, ow * 4, SDL_PIXELFORMAT_ARGB8888);
    if (s) {
        SDL_SaveBMP(s, path);
        SDL_FreeSurface(s);
    }
}

void Game::makeScenarios()
{
    auto takeCup = [&](int tx, int ty) {
        for (CupItem& c : cups) {
            if (c.tx == tx && c.ty == ty && !c.taken) {
                c.taken = true;
                lvl.rows[c.ty][c.tx] = '.';
                ++cupsGot;
                score += CUP_SCORE;
            }
        }
    };

    // 0 — титульный экран
    resetWorld(0);
    state = ST_TITLE;
    render();
    screenshot("shot_title.bmp");
    SDL_RenderPresent(ren);

    requestExit(EXIT_GAME);
    render();
    screenshot("shot_exit_game.bmp");
    SDL_RenderPresent(ren);
    exitAction = EXIT_NONE;

    // 0b — настройки управления
    resetWorld(0);
    state = ST_SETTINGS;
    menuIndex = 1;
    settingsIndex = 4;
    settingsSlot = 1;
    render();
    screenshot("shot_settings.bmp");
    SDL_RenderPresent(ren);

    // 0c — сетевое меню: имя и шесть героев
    resetWorld(0);
    state = ST_MULTIPLAYER;
    netMode = NET_OFF;
    playerName = "КОЛЯН";
    avatarIndex = 2;
    mpFocus = 1;
    netStatus.clear();
    render();
    screenshot("shot_multiplayer.bmp");
    SDL_RenderPresent(ren);

    // 0d — лобби: список игроков, герои и чат
    resetWorld(0);
    state = ST_LOBBY;
    netMode = NET_HOST;
    netLocalId = 1;
    netHostId = 1;
    netGame = false;
    avatarIndex = 0;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    {
        NetPlayer a;
        a.id = 1; a.name = "КОЛЯН"; a.avatar = 0;
        a.host = true; a.local = true;
        netPlayers.push_back(a);
        NetPlayer b;
        b.id = 2; b.name = "ЛЁХА"; b.avatar = 1;
        netPlayers.push_back(b);
        NetPlayer c;
        c.id = 3; c.name = "ТОЛЯН"; c.avatar = 2;
        netPlayers.push_back(c);
    }
    mpRefreshRemotes();
    mpAddChat("СИСТЕМА", "ЛОББИ СОЗДАНО");
    mpAddChat("ЛЁХА", "ПРИВЕТ! ГОТОВ К ЗАБЕГУ?");
    mpAddChat("КОЛЯН", "ДА, СОБИРАЕМ КУБКИ И К ДВЕРИ");
    netStatus = "ЛОББИ ГОТОВО. ЖДЁМ ИГРОКОВ";
    render();
    screenshot("shot_lobby.bmp");
    SDL_RenderPresent(ren);
    netMode = NET_OFF;
    netLocalId = netHostId = 0;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    netStatus.clear();

    // 0e - сетевой DEATHMATCH: крыша, здоровье и таблица фрагов
    resetWorld(0);
    netMode = NET_HOST;
    netLocalId = 1;
    netHostId = 1;
    netGame = true;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();
    {
        NetPlayer a;
        a.id = 1; a.name = "КОЛЯН"; a.avatar = 0;
        a.host = true; a.local = true;
        netPlayers.push_back(a);
        NetPlayer b;
        b.id = 2; b.name = "ЛЁХА"; b.avatar = 1;
        netPlayers.push_back(b);
        NetPlayer c;
        c.id = 3; c.name = "ТОЛЯН"; c.avatar = 2;
        netPlayers.push_back(c);
    }
    mpStartCoop(1357, 7, 1);
    // Для кадра ставим соперников рядом с Коляном, хотя в бою они
    // возрождаются в разных концах крыши.
    for (size_t i = 0; i < netRemotes.size(); ++i) {
        netRemotes[i].body.x = netRemotes[i].targetX =
            player.x + 42.0f + i * 38.0f;
        netRemotes[i].body.y = netRemotes[i].targetY = player.y;
    }
    dmHp = 70;
    dmArmor = 4;
    dmWeapon = 1;
    mag = 23;
    dmAmmo[1] = 23;
    dmFrags = 4;
    netPlayers[0].frags = 4;
    netPlayers[0].hp = 70;
    netPlayers[0].armor = 4;
    netPlayers[1].frags = 3;
    netPlayers[1].hp = 100;
    netPlayers[2].frags = 2;
    netPlayers[2].hp = 40;
    if (!netRemotes.empty()) {
        netRemotes[0].frags = 3; netRemotes[0].hp = 100;
    }
    if (netRemotes.size() > 1) {
        netRemotes[1].frags = 2; netRemotes[1].hp = 40;
    }
    introTimer = 20.0f;
    snapCamera();
    render();
    screenshot("shot_deathmatch.bmp");
    SDL_RenderPresent(ren);
    netMode = NET_OFF;
    netLocalId = netHostId = 0;
    netGame = false;
    mpMode = 0;
    dmHp = DM_HP;
    dmArmor = DM_ARMOR_HITS;
    dmFrags = 0;
    dmWeapon = 0;
    dmAmmo[0] = MAG_SIZE;
    dmAmmo[1] = DM_RIFLE_MAG;
    mag = MAG_SIZE;
    dmWinnerId = 0;
    netPlayers.clear();
    netRemotes.clear();
    netChat.clear();

    // 1 — самое начало
    resetWorld(0);
    state = ST_PLAY;
    introTimer = 1.5f;
    render();
    screenshot("shot_start.bmp");
    SDL_RenderPresent(ren);

    requestExit(EXIT_LEVEL);
    render();
    screenshot("shot_exit_level.bmp");
    SDL_RenderPresent(ren);
    exitAction = EXIT_NONE;

    // 1b — подвал: браток с пистолетом и пуля в полёте
    resetWorld(0);
    state = ST_PLAY;
    {
        Monster thrower;
        bool found = false;
        for (const Monster& m : monsters) {
            if (m.type == 2) { thrower = m; found = true; break; }
        }
        monsters.clear();
        if (found) {
            thrower.b.x = 120 * 16.0f;
            thrower.b.y = 42 * 16.0f - thrower.b.h;
            thrower.homeX = thrower.b.x;
            thrower.homeY = thrower.b.y;
            thrower.b.facing = -1;
            thrower.throwCd = 0.0f;
            monsters.push_back(thrower);
        }
    }
    player.x = 110 * 16.0f;
    player.y = 42 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    for (int i = 0; i < 120; ++i) update(1.0f / 120.0f, Input{});
    snapCamera();
    render();
    screenshot("shot_basement.bmp");
    SDL_RenderPresent(ren);

    // 1c — ступени-зигзаг
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    player.x = 48 * 16.0f + 19.0f;
    player.y = 41 * 16.0f - PLAYER_H;
    player.vx = player.vy = 0;
    player.grounded = true;
    player.facing = 1;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_stairs.bmp");
    SDL_RenderPresent(ren);

    // 1d — паук на потолке и спуск на паутине
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    {
        Monster m;
        m.type = 0;
        m.b.w = 16;
        m.b.h = 18;
        m.b.x = 83 * 16.0f;
        m.b.y = 420.0f;          // потолок нижней галереи (ряд 25)
        m.ceilingY = m.b.y;
        m.b.facing = 1;
        m.hp = m.maxHp = 3;
        monsters.push_back(m);
    }
    player.x = 83 * 16.0f + 3.0f;
    player.y = 32 * 16.0f - PLAYER_H;
    player.vx = player.vy = 0;
    player.grounded = true;
    player.facing = 1;
    player.invuln = 0;
    snapCamera();
    for (int i = 0; i < 4; ++i) update(1.0f / 120.0f, Input{});
    player.invuln = 99.0f;
    for (int i = 0; i < 200 && (monsters.empty() ||
         monsters.front().webState != 2); ++i)
        update(1.0f / 120.0f, Input{});
    player.invuln = 0.0f;         // иначе Колян мигает и может не попасть в кадр
    camY = 380.0f;
    introTimer = 20.0f;
    render();
    screenshot("shot_spider.bmp");
    SDL_RenderPresent(ren);

    // 2 — бальный зал нижнего этажа
    resetWorld(0);
    state = ST_PLAY;
    takeCup(10, 7);
    player.x = 62 * 16.0f;
    player.y = 482.0f;
    player.facing = 1;
    snapCamera();
    addScorePopup(CUP_SCORE, SDL_Color{255, 226, 140, 255});
    introTimer = 20.0f;
    render();
    screenshot("shot_ballroom.bmp");
    SDL_RenderPresent(ren);

    // 3 — бой: диагональный выстрел вверх по братку
    resetWorld(0);
    state = ST_PLAY;
    monsters.clear();
    player.x = 17 * 16.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.lookY = -1;
    player.grounded = true;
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
        m.seed = 1.7f;
        monsters.push_back(m);
    }
    snapCamera();
    introTimer = 20.0f;
    {
        Input in;
        in.lookUp = true;
        in.shootPressed = true;
        update(1.0f / 120.0f, in);
        // Даём вспышке чуть погаснуть, но держим прицел вверх: видны трассеры.
        for (int i = 0; i < 8; ++i) {
            Input hold;
            hold.lookUp = true;
            update(1.0f / 120.0f, hold);
        }
    }
    snapCamera();
    render();
    screenshot("shot_combat.bmp");
    SDL_RenderPresent(ren);

    // 4 — верхний этаж
    resetWorld(0);
    state = ST_PLAY;
    takeCup(10, 7);
    takeCup(125, 24);
    player.x = 8 * 16.0f;
    player.y = 98.0f;
    player.facing = 1;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_upper.bmp");
    SDL_RenderPresent(ren);

    // 5 — парадная дверь в подвале
    resetWorld(0);
    state = ST_PLAY;
    for (CupItem& c : cups) {
        if (!c.taken) {
            c.taken = true;
            lvl.rows[c.ty][c.tx] = '.';
            ++cupsGot;
            score += CUP_SCORE;
        }
    }
    player.x = 150 * 16.0f;
    player.y = 42 * 16.0f - PLAYER_H;
    player.vx = player.vy = 0;
    player.grounded = true;
    player.facing = 1;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_door.bmp");
    SDL_RenderPresent(ren);

    // 5b — слайды между первым и вторым уровнем
    resetWorld(0);
    beginSlides(1);
    render();
    screenshot("shot_slide1.bmp");
    SDL_RenderPresent(ren);

    slideIndex = 1;
    render();
    screenshot("shot_slide2.bmp");
    SDL_RenderPresent(ren);

    // 5b2 — слайд после второго уровня: стена с надписью «ЛЁХА БЫЛ ЗДЕСЬ»
    resetWorld(1);
    beginSlides(2);
    render();
    screenshot("shot_slide3.bmp");
    SDL_RenderPresent(ren);

    // 5b3 — слайд перед парковкой: джип Лёхиного водилы
    resetWorld(2);
    beginSlides(3);
    render();
    screenshot("shot_slide_parking.bmp");
    SDL_RenderPresent(ren);

    // 5b4 — два слайда после джипа: записка и Лёха
    resetWorld(3);
    beginSlides(4);
    render();
    screenshot("shot_slide_notice.bmp");
    SDL_RenderPresent(ren);

    slideIndex = 1;
    render();
    screenshot("shot_slide_alexey.bmp");
    SDL_RenderPresent(ren);

    // 5c — DEV: секретная дверь и экран выбора уровня
    resetWorld(0);
    state = ST_PLAY;
    player.facing = 1;
    toggleSecretDoor();
    introTimer = 20.0f;
    snapCamera();
    render();
    screenshot("shot_devdoor.bmp");
    SDL_RenderPresent(ren);

    state = ST_LEVEL_SELECT;
    levelSelectIndex = 1;
    render();
    screenshot("shot_levelselect.bmp");
    SDL_RenderPresent(ren);

    // 6 — второй уровень: винтовая шахта-зигзаг на нижнем этаже
    resetWorld(1);
    state = ST_PLAY;
    player.x = 40 * 16.0f;
    player.y = 482.0f;
    player.facing = 1;
    takeCup(12, 7);
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_level2.bmp");
    SDL_RenderPresent(ren);

    // 6b — доберман: низкий хитбокс и погоня
    resetWorld(1);
    state = ST_PLAY;
    monsters.clear();
    player.x = 40 * 16.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    {
        Monster d;
        d.type = 3;
        d.b.w = 24;
        d.b.h = 14;
        d.b.x = 45 * 16.0f;
        d.b.y = 32 * 16.0f - d.b.h;
        d.b.facing = -1;
        d.hp = d.maxHp = 2;
        d.homeX = d.b.x;
        d.homeY = d.b.y;
        d.anim = 2.4f;
        monsters.push_back(d);
    }
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_doberman.bmp");
    SDL_RenderPresent(ren);

    // 6c — выход со второго уровня: дверь-лифт с собранными кубками
    resetWorld(1);
    state = ST_PLAY;
    for (CupItem& c : cups) c.taken = true;
    cupsGot = static_cast<int>(cups.size());
    player.x = 150 * 16.0f + 3.0f;
    player.y = 32 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_elevator.bmp");
    SDL_RenderPresent(ren);

    // 6d — третий уровень: мраморный вестибюль, платформы и пропасть
    resetWorld(2);
    state = ST_PLAY;
    player.x = 36 * 16.0f + 3.0f;
    player.y = (lvl.h - 6) * TILE - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    takeCup(43, 7);
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_level3.bmp");
    SDL_RenderPresent(ren);

    // 6e — четвёртый уровень: ночная парковка, бетонные блоки и босс у джипа
    resetWorld(3);
    state = ST_PLAY;
    player.x = 7 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (Monster& m : monsters) {
        if (m.type == 4) {
            m.anim = 1.3f;
            m.hp = 42;
        }
    }
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_parking.bmp");
    SDL_RenderPresent(ren);

    // 6e2 — босс парковки повержен: выпали пять золотых слитков по 2500
    resetWorld(3);
    state = ST_PLAY;
    score = 0;
    player.x = 22 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (Monster& m : monsters) {
        if (m.type == 4) {
            for (int i = 0; i < BOSS_HP; ++i) damageMonster(m, 1, 1.0f);
        }
    }
    monsters.clear();
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_parking_loot.bmp");
    SDL_RenderPresent(ren);

    // 6f — пятый уровень: заброшенная лесопилка, пила и кубок на настиле
    resetWorld(4);
    state = ST_PLAY;
    player.x = 40 * 16.0f + 3.0f;
    player.y = 20 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_sawmill.bmp");
    SDL_RenderPresent(ren);

    // 6g — дверь лесопилки: все кубки собраны, замки горят
    resetWorld(4);
    state = ST_PLAY;
    monsters.clear();
    for (CupItem& c : cups) {
        c.taken = true;
        lvl.rows[c.ty][c.tx] = '.';
    }
    cupsGot = static_cast<int>(cups.size());
    player.x = 93 * 16.0f + 3.0f;
    player.y = 11 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_sawmill_door.bmp");
    SDL_RenderPresent(ren);

    // 6h — шестой уровень: заброшенный вокзал, платформа, пеньки и чемодан
    resetWorld(5);
    state = ST_PLAY;
    player.x = 39 * 16.0f + 3.0f;
    player.y = 9 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    takeCup(70, 8);
    suitcases.clear();
    {
        Suitcase sc;
        sc.x = 36 * 16.0f + 1.5f;
        sc.y = 2 * 16.0f;
        sc.vy = 110.0f;
        suitcases.push_back(sc);
    }
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_station.bmp");
    SDL_RenderPresent(ren);

    // 6i — нижние пути: пропасти между рельсами и багаж на платформе
    resetWorld(5);
    state = ST_PLAY;
    player.x = 37 * 16.0f + 3.0f;
    player.y = 19 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_station_rails.bmp");
    SDL_RenderPresent(ren);

    // 6j — седьмой уровень: нижний этаж особняка, братки, собака и паук
    resetWorld(6);
    state = ST_PLAY;
    player.x = 44 * 16.0f + 3.0f;
    player.y = 58 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    takeCup(50, 57);
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_mansion.bmp");
    SDL_RenderPresent(ren);

    // 6j2 — пятый этаж: метатель гранат, братки и кубок под крышей
    resetWorld(6);
    state = ST_PLAY;
    player.x = 40 * 16.0f + 3.0f;
    player.y = 18 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    takeCup(55, 17);
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_mansion_upper.bmp");
    SDL_RenderPresent(ren);

    // 6k — дверь особняка на крыше: все кубки собраны, замки горят
    resetWorld(6);
    state = ST_PLAY;
    monsters.clear();
    for (CupItem& c : cups) {
        c.taken = true;
        lvl.rows[c.ty][c.tx] = '.';
    }
    cupsGot = static_cast<int>(cups.size());
    player.x = 66 * 16.0f + 3.0f;
    player.y = 8 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_mansion_door.bmp");
    SDL_RenderPresent(ren);

    // 6m — крыша особняка: финальный гигант, площадки и гранаты крестом
    resetWorld(7);
    state = ST_PLAY;
    player.x = 39 * 16.0f + 3.0f;
    player.y = 7 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (Monster& m : monsters) {
        if (m.type == 4) {
            m.anim = 1.1f;
            m.hp = 96;
            throwBossGrenade4(m.b);
        }
    }
    updateGrenades(0.30f);
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof.bmp");
    SDL_RenderPresent(ren);

    // 6m2 — экзоскелет сломан на половине здоровья: остался маленький пилот
    resetWorld(7);
    state = ST_PLAY;
    player.x = 33 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (Monster& m : monsters) {
        if (m.type == 4) {
            m.anim = 1.1f;
            for (int i = 0; i < BOSS8_HP / 2; ++i)
                damageMonster(m, 1, 1.0f);
        }
    }
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof_broken.bmp");
    SDL_RenderPresent(ren);

    // 6m3 — босс повержен: на крыше остались пять бриллиантов по 5000
    resetWorld(7);
    state = ST_PLAY;
    score = 0;
    player.x = 33 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (Monster& m : monsters) {
        if (m.type == 4) {
            for (int i = 0; i < BOSS8_HP; ++i) damageMonster(m, 1, 1.0f);
        }
    }
    monsters.clear();
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof_loot.bmp");
    SDL_RenderPresent(ren);

    // 6m3b — чемодан Лёхи открывается: внутри пачки долларов
    resetWorld(7);
    state = ST_CASE;
    caseTimer = CASE_TIME * 0.8f;
    render();
    screenshot("shot_roof_case.bmp");
    SDL_RenderPresent(ren);

    // 6m3c — слайд от братвы после анимации чемодана
    beginCaseSlide();
    render();
    screenshot("shot_roof_case_slide.bmp");
    SDL_RenderPresent(ren);

    // 6m4 — полноэкранная сцена: с головы трупа срывают маску
    resetWorld(7);
    state = ST_MASK;
    maskTimer = MASK_TIME * 0.62f;
    roofMaskThud = true;
    render();
    screenshot("shot_roof_mask.bmp");
    SDL_RenderPresent(ren);

    // 6m5 — слайд после маски прямо на арене
    beginMaskSlide();
    render();
    screenshot("shot_roof_lexa_slide.bmp");
    SDL_RenderPresent(ren);

    // 6m6 — вторая волна: братки с пистолетами
    resetWorld(7);
    state = ST_PLAY;
    monsters.clear();
    beginRoofStage(2);
    player.x = 62 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof_wave2.bmp");
    SDL_RenderPresent(ren);

    // 6m7 — четвёртая стадия: сам Лёха с гранатой в руке
    resetWorld(7);
    state = ST_PLAY;
    monsters.clear();
    beginRoofStage(4);
    player.x = 33 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    for (Monster& m : monsters) {
        if (m.type == 4 && m.lexa) {
            m.anim = 1.1f;
            throwBossGrenade4(m.b);
        }
    }
    updateGrenades(0.22f);
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof_lexa.bmp");
    SDL_RenderPresent(ren);

    // 6m8 — из Лёхи выпали бриллианты, украшения и чемодан
    resetWorld(7);
    state = ST_PLAY;
    monsters.clear();
    bossDefeated = true;
    spawnLexaLoot(40 * 16.0f, 17 * 16.0f);
    player.x = 33 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof_lexa_loot.bmp");
    SDL_RenderPresent(ren);

    // 6n — дверь на крыше после победы над Лёхой
    resetWorld(7);
    state = ST_PLAY;
    monsters.clear();
    bossDefeated = true;
    player.x = 73 * 16.0f + 3.0f;
    player.y = 17 * 16.0f - PLAYER_H;
    player.facing = 1;
    player.vx = player.vy = 0;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    render();
    screenshot("shot_roof_door.bmp");
    SDL_RenderPresent(ren);

    // 6l — два слайда после вокзала: дорога к особняку и «бежать некуда»
    resetWorld(5);
    beginSlides(6);
    render();
    screenshot("shot_slide_mansion.bmp");
    SDL_RenderPresent(ren);

    slideIndex = 1;
    render();
    screenshot("shot_slide_nowhere.bmp");
    SDL_RenderPresent(ren);

    // 7 — победа на крыше заброшенного особняка
    resetWorld(7);
    monsters.clear();
    bossDefeated = true;
    state = ST_WIN;
    kills = 13;
    score = 35000;
    spawnConfetti();
    spawnConfetti();
    for (int i = 0; i < 75; ++i) updateParticles(1.0f / 60.0f);
    render();
    screenshot("shot_win.bmp");
    SDL_RenderPresent(ren);

    // 8 — анимация смерти от паука
    resetWorld(0);
    state = ST_PLAY;
    player.x = 17 * 16.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    lives = 2;
    deathCause = DEATH_SPIDER;
    deathTimer = 1.45f;
    titleBlink = 0.25f;
    state = ST_DYING;
    render();
    screenshot("shot_death.bmp");
    SDL_RenderPresent(ren);

    // 8b — браток с битой сносит Коляну голову
    deathCause = DEATH_BAT;
    deathTimer = 1.60f;
    render();
    screenshot("shot_death_bat.bmp");
    SDL_RenderPresent(ren);

    // 8c — пуля между глаз (вид в профиль)
    resetWorld(0);
    state = ST_PLAY;
    player.x = 17 * 16.0f;
    player.y = 482.0f;
    player.facing = 1;
    player.grounded = true;
    snapCamera();
    introTimer = 20.0f;
    lives = 2;
    deathCause = DEATH_BULLET;
    deathTimer = 1.20f;
    titleBlink = 0.25f;
    state = ST_DYING;
    render();
    screenshot("shot_death_bullet.bmp");
    SDL_RenderPresent(ren);

    // 8d — доберман сбивает верхнюю часть Коляна
    deathCause = DEATH_DOBERMAN;
    deathTimer = 1.65f;
    render();
    screenshot("shot_death_dog.bmp");
    SDL_RenderPresent(ren);

    // 8e — чемодан встаёт на место головы, куртка краснеет от крови
    deathCause = DEATH_SUITCASE;
    deathTimer = 1.15f;
    render();
    screenshot("shot_death_suitcase.bmp");
    SDL_RenderPresent(ren);

    // 8f — падение: Колян плашмя и красное пятно под ним
    deathCause = DEATH_FALL;
    deathTimer = 1.90f;
    render();
    screenshot("shot_death_fall.bmp");
    SDL_RenderPresent(ren);

    // 9 — экран поражения
    resetWorld(0);
    state = ST_PLAY;
    kills = 7;
    lives = 0;
    deathCause = DEATH_BAT;
    deathTimer = 0;
    titleBlink = 0.25f;
    state = ST_GAMEOVER;
    render();
    screenshot("shot_gameover.bmp");
    SDL_RenderPresent(ren);
}

} // namespace kolek
