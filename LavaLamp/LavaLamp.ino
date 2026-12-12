// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
//
// Adapted from ESP32-DrStrangePortal for LavaLamp.
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include "Config.h"
#include "Lamp.h"

lava::Lamp lamp;

uint16_t* strips[2] = {nullptr, nullptr};

int16_t offsetX = 0, offsetY = 0;
bool ready = false;

uint32_t lastFrameMs = 0;

uint32_t fpsFrames = 0, fpsStartMs = 0, fpsWorkUs = 0;

void showError(const char* message) {
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextColor(TFT_ORANGE);
    M5.Display.setCursor(4, 4);
    M5.Display.println(message);
    Serial.println(message);
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    M5.Display.setRotation(config::Rotation);
    M5.Display.setBrightness(config::Brightness);
    M5.Display.fillScreen(TFT_BLACK);

    const int w = M5.Display.width(), h = M5.Display.height();
    const int renderW = h*135/240, renderH = h;
    if (renderW > w) { showError("Use portrait mode"); return; }
    offsetX = (w - renderW) / 2;
    offsetY = (h - renderH) / 2;

    if (!lamp.begin(renderW, renderH)) { showError("Lamp: not enough RAM"); return; }

    // Strip buffers must be in internal, DMA-capable RAM.
    const size_t stripBytes = size_t(renderW) * config::StripRows * sizeof(uint16_t);
    for (auto& s : strips) {
        s = static_cast<uint16_t*>(heap_caps_malloc(stripBytes, MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!s) { showError("Strips: not enough RAM"); return; }
    }

    Serial.printf("Lamp %dx%d, renderer %u bytes, free heap %u\n", renderW, renderH,
                  unsigned(lamp.memoryBytes()), unsigned(ESP.getFreeHeap()));
    ready = true;
    lastFrameMs = fpsStartMs = millis();
}

void pushFrame() {
    const int rows = lamp.height();
    const int outW = lamp.width();
    M5.Display.startWrite();
    int buffer = 0;
    for (int y = 0; y < rows; y += config::StripRows) {
        const int n = rows - y < config::StripRows ? rows - y : config::StripRows;
        uint16_t* strip = strips[buffer];
        buffer ^= 1;
        // Byte-swapped pixels go to the display as they are: no conversion on the way.
        lamp.composeRows(y, n, strip, true);
        M5.Display.pushImageDMA(offsetX, offsetY + y, outW, n,
                                reinterpret_cast<const lgfx::swap565_t*>(strip));
    }
    M5.Display.waitDMA();
    M5.Display.endWrite();
}

void loop() {
    M5.update();
    if (!ready) { delay(100); return; }

    const uint32_t now = millis();
    const uint32_t dt = now - lastFrameMs;
    lastFrameMs = now;

    if (M5.BtnA.wasClicked()) lamp.stir();
    if (M5.BtnB.wasClicked()) lamp.nextTheme();
    if (M5.BtnA.wasHold()) lamp.togglePause();
    float ax=0, ay=0, az=0;
    if (M5.Imu.isEnabled()) {
        M5.Imu.getAccel(&ax,&ay,&az);
        lamp.tilt(-ax,ay);
    }
    const uint32_t workStart = micros();
    lamp.update(dt);
    pushFrame();
    fpsWorkUs += micros() - workStart;

    if (config::PrintFps && ++fpsFrames == 60) {
        const uint32_t elapsed = millis() - fpsStartMs;
        Serial.printf("%.1f FPS, %.1f ms render+push per frame\n", 60000.0f / elapsed, fpsWorkUs / 60000.0f);
        fpsFrames = 0; fpsWorkUs = 0; fpsStartMs = millis();
    }

    const uint32_t spent = millis() - now;
    if (spent < config::MinFrameMs) delay(config::MinFrameMs - spent);
}
