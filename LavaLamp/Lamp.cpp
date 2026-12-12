// SPDX-License-Identifier: Apache-2.0
#include "Lamp.h"
#include <new>
#include <math.h>
#include <algorithm>
#include <string.h>

namespace lava {
constexpr int W=135,H=240,FW=69,FH=121;
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static float clamp(float x,float a,float b) { return std::max(a,std::min(b,x)); }
static float radius(float y) { return y<155?23+(y-22)*.205f:50-(y-155)*.52f; }
size_t Lamp::memoryBytes() const { return sizeof(*this)+2*(W*H+FW*FH); }

bool Lamp::begin(int w,int h) {
    if (w<90 || w>270 || h<160 || h>480) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    field_.reset(new(std::nothrow) uint16_t[FW*FH]);
    if (!pixels_ || !field_) return false;
    w_=w; h_=h; clock_=carry_=0; theme_=0; paused_=false;
    gx_=0; gy_=1;
    const Drop initial[]={
        {-4,37,14,-4,6,-.6f},{13,59,6,1,7,-.5f},{-14,79,12,2,-15,.7f},
        {12,103,17,5,12,-.7f},{-20,129,9,-3,-9,.5f},{-5,159,18,3,-15,.8f},
        {26,146,7,0,9,-.6f},{-25,171,10,5,-12,.9f},{5,73,4,0,-13,.8f}
    };
    memcpy(drops_,initial,sizeof(drops_));
    draw();
    return true;
}
void Lamp::tilt(float x,float y) {
    // When lying flat the sensor has no preferred direction in the display plane.
    if (x*x+y*y<.05f) { gx_=0; gy_=1; return; }
    gx_=clamp(x*config::TiltGain,-1,1);
    gy_=clamp(y,-1,1);
}
void Lamp::stir() {
    if (paused_) return;
    for (auto& b:drops_) {
        b.vx=clamp(b.vx+(b.y-100)*1.5f,-105,105);
        b.vy=clamp(b.vy-b.x*4,-100,100);
    }
}
bool Lamp::bounded() const {
    for (const auto& b:drops_)
        if (!(b.y>=22 && b.y<=186 && fabsf(b.x)<=radius(b.y))) return false;
    return true;
}
void Lamp::step() {
    constexpr float dt=.025f;
    clock_=(clock_+25)%120000;
    float t=clock_*.001f;
    // A soft repulsion keeps neighbouring centres distinct while their surfaces join.
    for (int i=0;i<9;i++) for (int j=0;j<i;j++) {
        Drop& a=drops_[i]; Drop& b=drops_[j];
        float x=a.x-b.x,y=a.y-b.y,d=sqrtf(x*x+y*y+.1f);
        float push=std::max(0.f,a.r+b.r+3-d)*dt*6/d;
        a.vx+=x*push; b.vx-=x*push; a.vy+=y*push; b.vy-=y*push;
    }
    int i=0;
    for (auto& b:drops_) {
        float limit=radius(b.y)-b.r*.72f;
        float projection=b.y*gy_+b.x*gx_;
        float low=100*gy_+fabsf(gy_)*49+fabsf(gx_)*limit*.64f;
        float high=100*gy_-fabsf(gy_)*49-fabsf(gx_)*limit*.64f;
        if (projection>low) b.heat=std::min(1.f,b.heat+dt*1.35f);
        if (projection<high) b.heat=std::max(-1.f,b.heat-dt*1.35f);
        float lift=-config::Gravity*b.heat;
        float eddy=16*sinf(t*1.45f+i*2.7f)+b.heat*11;
        b.vx+=(lift*gx_+eddy*gy_-config::Drag*b.vx)*dt;
        b.vy+=(lift*gy_-eddy*gx_-config::Drag*b.vy)*dt;
        b.x+=b.vx*dt; b.y+=b.vy*dt;
        float y=clamp(b.y,23+b.r*.55f,185-b.r*.48f);
        if (y!=b.y) b.vy*=-.4f;
        b.y=y;
        limit=radius(b.y)-b.r*.72f;
        float x=clamp(b.x,-limit,limit);
        if (x!=b.x) b.vx*=-.4f;
        b.x=x;
        ++i;
    }
}
void Lamp::update(uint32_t dt) {
    if (!paused_) {
        carry_+=std::min(dt,uint32_t(1000));
        while (carry_>=25) { step(); carry_-=25; }
    }
    draw();
}

// Compact cubic kernels at half resolution. One shared isosurface naturally
// produces bridges between nearby blobs and splits them as they drift apart.
void Lamp::splat(float x,float y,float rx,float ry) {
    float ax=1/(4.6f*rx*rx),ay=1/(4.6f*ry*ry);
    int left=std::max(0,int(x*.5f-1.1f*rx)),right=std::min(FW-1,int(x*.5f+1.1f*rx+1));
    int top=std::max(0,int(y*.5f-1.1f*ry)),bottom=std::min(FH-1,int(y*.5f+1.1f*ry+1));
    for (int j=top;j<=bottom;j++) for (int i=left;i<=right;i++) {
        float dx=2*i-x,dy=2*j-y;
        float f=1-dx*dx*ax-dy*dy*ay;
        if (f>0) field_[j*FW+i]+=uint16_t(550*f*f*f);
    }
}
static uint16_t metal(int x,int r,int y) {
    int u=x*100/r;
    int v=38+(100-abs(u))/2+std::max(0,132-abs(u+44)*6)+std::max(0,78-abs(u-72)*5);
    v+=y%3*3;
    if (abs(u)>94) v=125;
    return rgb(v,v+4,v+17);
}
void Lamp::draw() {
    memset(field_.get(),0,FW*FH*2);
    for (auto b:drops_) {
        float stretch=std::min(.28f,fabsf(b.vy)*.006f);
        splat(67+b.x,b.y,b.r/(1+stretch),b.r*(1+stretch));
    }
    splat(67,190,49,15);
    splat(67,19,23,9);
    for (int j=0;j<H;j++) {
        int r=int(radius(float(j)));
        for (int i=0;i<W;i++) {
            int x=i-67,a=abs(x),edge=r-a;
            int halo=std::max(0,24-abs(edge))*std::max(0,105-abs(j-135))/100;
            uint16_t c=rgb(5+halo,3,14+halo*2);
            if (j>=22 && j<186 && edge>=0) {
                int k=(j/2)*FW+i/2;
                int f=field_[k],right=field_[k+1],down=field_[k+FW],diag=field_[k+FW+1];
                int v=((i&1)?right+f:2*f);
                if (j&1) v=(v+((i&1)?down+diag:2*down))/2;
                v/=2;
                int dx=right-f,dy=down-f;
                int glow=std::min(230,v*3/4);
                int liquid=23+edge*2+glow/3+std::max(0,j-155)*2;
                int red=liquid/2+glow/2,green=liquid/10,blue=liquid+40;
                if (v>248) {
                    int rim=std::max(0,95-abs(v-267));
                    int shine=std::max(0,dx+dy-58);
                    red=255; green=32+std::min(165,(v-248)/2)+rim+shine;
                    blue=19+rim/3+shine;
                }
                if (theme_==1) {
                    if (v>248) { red=green/2; blue=170+green/2; green=250; }
                    else { red=liquid/12; green=liquid/2+glow/3; blue=liquid+30; }
                }
                if (theme_==2) {
                    if (v>248) { blue=120+green/2; green=green*3/4; }
                    else { red=liquid/2+glow/3; green=liquid/6; blue=liquid+16; }
                }
                int reflection=0;
                if (edge<=2) reflection=75-edge*30;
                if (x<0 && edge>=5 && edge<=8) reflection=std::max(0,124-abs(j-67)*2-abs(edge-6)*34);
                if (x>0 && edge==5) reflection=std::max(0,88-abs(j-140)*2);
                c=rgb(red+reflection,green+reflection,blue+reflection);
            }
            // Spun metal cap, flared pedestal and a narrow strip of light.
            if (j>=5 && j<22 && a<=20+j/5) c=metal(x,20+j/5,j);
            if (j>=186 && j<232) {
                int foot=j<209?34-(j-186)/2:23+(j-209)*4/5;
                if (a<=foot) c=metal(x,foot,j);
                if (j==186 && a<=34) c=rgb(255,209,141);
                if (j==209 && a<=23) c=rgb(30,26,38);
            }
            if (j>=232 && j<235 && a<=41) c=rgb(48,45,63);
            if (j>=219 && j<=220 && a<=3) c=paused_?rgb(255,90,35):rgb(92,248,232);
            pixels_[j*W+i]=c;
        }
    }
}
void Lamp::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
}
