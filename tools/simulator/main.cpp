// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
// Adapted desktop simulator: runs the real renderer (LavaLamp/Lamp.cpp) with a
// scripted lamp sequence, and writes PPM frames that make_images.ps1 turns
// into the README GIF and PNGs.
#include "Lamp.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

constexpr int ScreenW = 135, ScreenH = 240;  // M5StickC Plus in portrait
constexpr int FrameMs = 50;                  // 20 FPS GIF
constexpr int Zoom = 2;                      // screen pixels in the device mock-up
constexpr int Bezel = 14, Body = 22, Margin = 12;

struct Image {
    int w, h;
    std::vector<uint8_t> rgb;
    Image(int W, int H) : w(W), h(H), rgb(size_t(W) * H * 3, 0) {}
    void set(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        uint8_t* p = &rgb[(size_t(y) * w + x) * 3];
        p[0] = r; p[1] = g; p[2] = b;
    }
    void save(const fs::path& path) const {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n" << w << ' ' << h << "\n255\n";
        out.write(reinterpret_cast<const char*>(rgb.data()), std::streamsize(rgb.size()));
        if (!out) throw std::runtime_error("Cannot write " + path.string());
    }
};

void fillRounded(Image& img, int x0, int y0, int w, int h, int r, uint8_t R, uint8_t G, uint8_t B) {
    for (int y = y0; y < y0 + h; ++y) {
        for (int x = x0; x < x0 + w; ++x) {
            const int dx = x < x0 + r ? x0 + r - x : (x >= x0 + w - r ? x - (x0 + w - r - 1) : 0);
            const int dy = y < y0 + r ? y0 + r - y : (y >= y0 + h - r ? y - (y0 + h - r - 1) : 0);
            if (dx * dx + dy * dy <= r * r) img.set(x, y, R, G, B);
        }
    }
}

void blit(Image& img, int ox, int oy, const std::vector<uint16_t>& screen, int zoom) {
    for (int y = 0; y < ScreenH * zoom; ++y) {
        for (int x = 0; x < ScreenW * zoom; ++x) {
            const uint16_t c = screen[size_t(y / zoom) * ScreenW + x / zoom];
            img.set(ox + x, oy + y, uint8_t((c >> 11) * 255 / 31), uint8_t(((c >> 5) & 63) * 255 / 63),
                    uint8_t((c & 31) * 255 / 31));
        }
    }
}

// The screen inside a plain orange stick, as on the M5StickC Plus.
Image deviceFrame(const std::vector<uint16_t>& screen) {
    const int sw = ScreenW * Zoom, sh = ScreenH * Zoom;
    const int bodyW = sw + 2 * (Bezel + Body), bodyH = sh + 2 * (Bezel + Body);
    Image img(bodyW + 2 * Margin, bodyH + 2 * Margin);
    for (size_t i = 0; i < img.rgb.size(); i += 3) { img.rgb[i] = 22; img.rgb[i + 1] = 27; img.rgb[i + 2] = 34; }
    fillRounded(img, Margin, Margin, bodyW, bodyH, 34, 236, 98, 26);
    fillRounded(img, Margin + 6, Margin + 6, bodyW - 12, bodyH - 12, 30, 250, 112, 34);
    const int faceX = Margin + Body, faceY = Margin + Body;
    fillRounded(img, faceX, faceY, sw + 2 * Bezel, sh + 2 * Bezel, 14, 12, 12, 14);
    blit(img, faceX + Bezel, faceY + Bezel, screen, Zoom);
    return img;
}

Image bare(const std::vector<uint16_t>& screen, int zoom) {
    Image img(ScreenW * zoom, ScreenH * zoom);
    blit(img, 0, 0, screen, zoom);
    return img;
}

std::string frameName(int i) {
    char name[32];
    std::snprintf(name, sizeof(name), "frame-%03d.ppm", i);
    return name;
}

int main(int argc, char** argv) {
    try {
        const fs::path out = argc > 1 ? argv[1] : "frames";
        fs::create_directories(out);
        lava::Lamp scene;
        if (!scene.begin(ScreenW, ScreenH)) return 1;
        std::vector<uint16_t> screen(ScreenW*ScreenH);
        for (int t=0;t<8000;t+=FrameMs) {
            if (t==2500) scene.stir();
            scene.update(t?FrameMs:0);
            scene.composeRows(0,ScreenH,screen.data());
            auto device=deviceFrame(screen);
            device.save(out/frameName(t/FrameMs));
            if (t==500) bare(screen,3).save(out/"lamp.ppm");
            if (t==3800) bare(screen,3).save(out/"flow.ppm");
            if (t==6500) {
                Image themes(ScreenW*3,ScreenH);
                for (int k=0;k<3;k++) {
                    scene.update(0);
                    scene.composeRows(0,ScreenH,screen.data());
                    blit(themes,k*ScreenW,0,screen,1);
                    scene.nextTheme();
                }
                themes.save(out/"themes.ppm");
                device.save(out/"device.ppm");
            }
        }
        std::cout << "Renderer bytes: " << scene.memoryBytes() << '\n';
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
