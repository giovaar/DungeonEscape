#pragma once
#include <raylib.h>
#include <algorithm>

// Escalado por letterbox: mantiene la relación de aspecto al presentar la
// resolución virtual sobre una ventana de cualquier tamaño.
struct Letterbox {
    float scale = 1.f, offsetX = 0.f, offsetY = 0.f;

    static Letterbox fit(int screenW, int screenH, int virtualW, int virtualH) {
        Letterbox view;
        view.scale = std::min(float(screenW) / virtualW, float(screenH) / virtualH);
        const float dw = virtualW * view.scale, dh = virtualH * view.scale;
        view.offsetX = (screenW - dw) / 2.f;
        view.offsetY = (screenH - dh) / 2.f;
        return view;
    }

    Vector2 toVirtual(Vector2 screen) const {
        return {(screen.x - offsetX) / scale, (screen.y - offsetY) / scale};
    }
};
