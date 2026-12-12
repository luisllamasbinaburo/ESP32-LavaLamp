// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include <memory>
#include "Config.h"
namespace lava {
class Lamp {
public:
    bool begin(int width,int height);
    void update(uint32_t dt);
    void stir();
    void tilt(float x,float y);
    void togglePause() { paused_=!paused_; }
    void nextTheme() { theme_=(theme_+1)%3; }
    bool bounded() const;
    int width() const { return w_; }
    int height() const { return h_; }
    size_t memoryBytes() const;
    void composeRows(int y,int count,uint16_t* out,bool swap=false) const;
private:
    struct Drop { float x,y,r,vx,vy,heat; };
    Drop drops_[9]{};
    int w_=0,h_=0,theme_=0;
    float gx_=0,gy_=1;
    uint32_t carry_=0,clock_=0;
    bool paused_=false;
    std::unique_ptr<uint16_t[]> pixels_,field_;
    void step();
    void draw();
    void splat(float x,float y,float rx,float ry);
};
}
