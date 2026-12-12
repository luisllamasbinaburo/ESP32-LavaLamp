// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
// All tunable values live here. The renderer (Lamp.cpp) has no Arduino
// dependency, so the same numbers drive the desktop simulator.
#pragma once
#include <stdint.h>

namespace config {

// ---- Display --------------------------------------------------------------
constexpr uint8_t  Brightness      = 200;   // backlight, 0-255
constexpr uint8_t  Rotation        = 0;     // portrait
constexpr uint8_t  StripRows       = 8;     // rows per DMA strip (two strips are double-buffered)
constexpr uint32_t MinFrameMs      = 25;    // cap at ~40 FPS; slower boards just run slower
constexpr bool     PrintFps        = true;  // report frame time on the serial monitor

constexpr float Gravity = 48.f;
constexpr float Drag = 1.6f;
constexpr float TiltGain = 1.0f;

}  // namespace config
