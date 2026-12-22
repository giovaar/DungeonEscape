#pragma once
#include <raylib.h>
#include "Viewport.h"

// Capa opcional de controles táctiles. Solo se dibuja o muestrea cuando hay
// entrada táctil o al compilar para WebAssembly. Las zonas están en
// coordenadas virtuales; la transformación pantalla -> virtual la aporta Letterbox.
namespace touch {

struct Layout {
    Rectangle dpadUp, dpadDown, dpadLeft, dpadRight;
    Rectangle attack, dash, shield;
};

inline Layout layout() {
    return {
        {70, 470, 80, 60},     // D-pad arriba
        {70, 580, 80, 60},     // D-pad abajo
        {15, 510, 60, 80},     // D-pad izquierda
        {145, 510, 60, 80},    // D-pad derecha
        {850, 470, 100, 100},  // Atacar
        {760, 560, 90, 90},    // Dash
        {860, 360, 90, 90},    // Escudo
    };
}

inline bool active() {
#ifdef __EMSCRIPTEN__
    return true;
#else
    return GetTouchPointCount() > 0;
#endif
}

struct TouchState {
    Vector2 direction{};
    bool attack = false, dash = false, block = false;
};

inline TouchState sample(const Letterbox& view) {
    TouchState state;
    const Layout zones = layout();
    const int count = GetTouchPointCount();
    for (int i = 0; i < count; ++i) {
        const Vector2 point = view.toVirtual(GetTouchPosition(i));
        if (CheckCollisionPointRec(point, zones.dpadUp)) state.direction.y -= 1;
        else if (CheckCollisionPointRec(point, zones.dpadDown)) state.direction.y += 1;
        else if (CheckCollisionPointRec(point, zones.dpadLeft)) state.direction.x -= 1;
        else if (CheckCollisionPointRec(point, zones.dpadRight)) state.direction.x += 1;
        else if (CheckCollisionPointRec(point, zones.attack)) state.attack = true;
        else if (CheckCollisionPointRec(point, zones.dash)) state.dash = true;
        else if (CheckCollisionPointRec(point, zones.shield)) state.block = true;
    }
    return state;
}

inline void draw() {
    const Layout zones = layout();
    const Color pad = Fade(WHITE, 0.10f);
    const Color glyph = Fade(WHITE, 0.45f);
    DrawRectangleRec(zones.dpadUp, pad);
    DrawRectangleRec(zones.dpadDown, pad);
    DrawRectangleRec(zones.dpadLeft, pad);
    DrawRectangleRec(zones.dpadRight, pad);
    DrawRectangleLinesEx(zones.dpadUp, 2, glyph);
    DrawRectangleLinesEx(zones.dpadDown, 2, glyph);
    DrawRectangleLinesEx(zones.dpadLeft, 2, glyph);
    DrawRectangleLinesEx(zones.dpadRight, 2, glyph);
    DrawCircle(zones.dpadUp.x + zones.dpadUp.width / 2, zones.dpadUp.y + zones.dpadUp.height / 2 + 8, 9, glyph);
    DrawCircle(zones.dpadDown.x + zones.dpadDown.width / 2, zones.dpadDown.y + zones.dpadDown.height / 2 - 8, 9, glyph);
    DrawCircle(zones.dpadLeft.x + zones.dpadLeft.width / 2 + 8, zones.dpadLeft.y + zones.dpadLeft.height / 2, 9, glyph);
    DrawCircle(zones.dpadRight.x + zones.dpadRight.width / 2 - 8, zones.dpadRight.y + zones.dpadRight.height / 2, 9, glyph);

    const auto button = [&](Rectangle zone, const char* label) {
        DrawCircle(zone.x + zone.width / 2, zone.y + zone.height / 2, zone.width / 2, pad);
        DrawCircleLines(zone.x + zone.width / 2, zone.y + zone.height / 2, zone.width / 2, glyph);
        const int size = 20;
        DrawText(label, zone.x + zone.width / 2 - MeasureText(label, size) / 2,
                 zone.y + zone.height / 2 - size / 2, size, glyph);
    };
    button(zones.attack, "ATQ");
    button(zones.dash, "DASH");
    button(zones.shield, "ESC");
}

} // namespace touch
