#include "Game.h"
#include "Constants.h"
#include "AudioManager.h"
#include "Viewport.h"
#include "TouchControls.h"
#include <algorithm>
#include <exception>
#include <iostream>
#include <string_view>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace {
void presentFrame(RenderTexture2D target) {
    const Letterbox view = Letterbox::fit(GetScreenWidth(), GetScreenHeight(), cfg::width, cfg::height);
    BeginDrawing();
    ClearBackground(BLACK);
    // La textura de OpenGL está invertida: se voltea el rectángulo de origen.
    DrawTexturePro(target.texture,
        {0, 0, float(cfg::width), -float(cfg::height)},
        {view.offsetX, view.offsetY, cfg::width * view.scale, cfg::height * view.scale},
        {0, 0}, 0, WHITE);
    EndDrawing();
}
}

static Input keyboard() {
    const auto held = [](int a, int b) {
        return IsKeyDown(a) || IsKeyDown(b) ? 1.0f : 0.0f;
    };
    return {{held(KEY_D, KEY_RIGHT) - held(KEY_A, KEY_LEFT),
             held(KEY_S, KEY_DOWN) - held(KEY_W, KEY_UP)},
            IsKeyPressed(KEY_ENTER), IsKeyPressed(KEY_R), IsKeyPressed(KEY_F3),
            IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_J), IsKeyPressed(KEY_C),
            IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT) || IsKeyPressed(KEY_K),
            IsKeyDown(KEY_Q) || IsKeyDown(KEY_L), IsKeyPressed(KEY_H),
            int(IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) -
            int(IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))};
}

int Game::run(bool smokeTest) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (smokeTest ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(cfg::width, cfg::height, "GIO | Dungeon Escape C++");
    if (!IsWindowReady()) return 1;
    SetTargetFPS(60);

#ifdef __EMSCRIPTEN__
    static RenderTexture2D target = LoadRenderTexture(cfg::width, cfg::height);
#else
    RenderTexture2D target = LoadRenderTexture(cfg::width, cfg::height);
#endif

    const auto renderFrame = [&]() {
        BeginTextureMode(target);
        draw();
        EndTextureMode();
        presentFrame(target);
    };

    if (smokeTest) {
        // Tomar la captura tras dos cuadros mantiene ambos búferes en el mismo estado.
        for (auto state : {GameState::Title, GameState::Playing, GameState::Victory, GameState::GameOver}) {
            if (state == GameState::GameOver) player.TakeDamage(player.stats().hearts);
            screen = state;
            renderFrame();
            renderFrame();
            Image frame = LoadImageFromScreen();
            const bool saved = ExportImage(frame, state == GameState::Playing ? "build/play.png" :
                           state == GameState::Title ? "build/title.png" :
                           state == GameState::GameOver ? "build/gameover.png" : "build/victory.png");
            UnloadImage(frame);
            if (!saved) {
                UnloadRenderTexture(target);
                CloseWindow();
                return 1;
            }
        }
    } else {
        struct FrameState {
            AudioManager audio;
            std::vector<bool> seenItems;
            std::vector<int> previousHp;
        };
#ifdef __EMSCRIPTEN__
        static FrameState state;
        static auto frame = [this, target]() {
#else
        FrameState state;
        auto frame = [this, &state, target]() {
#endif
            auto& [audio, seenItems, previousHp] = state;
            // Pantalla completa / ventana.
            const bool altEnter = (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) && IsKeyPressed(KEY_ENTER);
            const bool fullscreen = IsKeyPressed(KEY_F11) || altEnter;
            if (fullscreen) ToggleFullscreen();
            Input input = keyboard();
            if (altEnter) input.enter = false; // Evita que Alt+Enter también confirme.
            // Controles táctiles opcionales.
            if (touch::active()) {
                const Letterbox view = Letterbox::fit(GetScreenWidth(), GetScreenHeight(), cfg::width, cfg::height);
                const touch::TouchState t = touch::sample(view);
                if (t.direction.x != 0 || t.direction.y != 0) input.direction = t.direction;
                input.attack = input.attack || t.attack;
                input.dash = input.dash || t.dash;
                input.block = input.block || t.block;
            }
            if (IsKeyPressed(KEY_M)) audio.toggleMute();
            const auto before = screen;
            const auto swing = player.swingId();
            const float dt = std::min(GetFrameTime(), 0.1f);
            update(dt, input);
            if (before != GameState::Playing || input.restart) {
                sparks.clear();
                seenItems.assign(map.objects().size(), false);
                previousHp.clear();
                for (const auto& enemy : patrols) previousHp.push_back(enemy.hp());
            } else {
                for (auto& spark : sparks) spark.age += dt;
                sparks.erase(std::remove_if(sparks.begin(), sparks.end(),
                    [](const Spark& spark) { return spark.age >= 0.3f; }), sparks.end());
                if (swing != player.swingId()) audio.play(Cue::Sword);
                for (size_t i = 0; i < seenItems.size(); ++i) {
                    const auto& item = map.objects()[i];
                    if (!item.used || seenItems[i]) continue;
                    seenItems[i] = true;
                    const Cue cue = item.type == ObjectType::Door ? Cue::Door :
                                    item.type == ObjectType::Key ? Cue::Key : Cue::Coin;
                    audio.play(cue);
                    sparks.push_back({{(item.x + 0.5f) * cfg::tile, (item.y + 0.5f) * cfg::tile},
                                      cue == Cue::Door ? cfg::steel : cfg::gold});
                }
                for (size_t i = 0; i < patrols.size(); ++i) {
                    if (previousHp[i] > patrols[i].hp()) {
                        audio.play(Cue::Hit);
                        sparks.push_back({patrols[i].position(), cfg::ivory});
                    }
                    previousHp[i] = patrols[i].hp();
                }
                if (screen == GameState::Victory) audio.play(Cue::Victory);
                if (screen == GameState::GameOver) audio.play(Cue::GameOver);
            }
            BeginTextureMode(target);
            draw();
            EndTextureMode();
            presentFrame(target);
        };
#ifdef __EMSCRIPTEN__
        emscripten_set_main_loop([] { frame(); }, 0, 1);
#else
        while (!WindowShouldClose()) frame();
#endif
    }
#ifndef __EMSCRIPTEN__
    UnloadRenderTexture(target);
#endif
    CloseWindow();
    return 0;
}

int main(int argc, char** argv) {
    try {
        // También permite ejecutar desde la carpeta build.
        if (!FileExists("maps/level1.txt")) ChangeDirectory(GetApplicationDirectory());
        if (!FileExists("maps/level1.txt")) ChangeDirectory("..");
#ifdef __EMSCRIPTEN__
        static Game game;
#else
        Game game;
#endif
        return game.run(argc > 1 && std::string_view(argv[1]) == "--smoke");
    } catch (const std::exception& e) {
        std::cerr << "Dungeon Escape: " << e.what() << '\n';
        return 1;
    }
}
