// SPDX-License-Identifier: Apache-2.0
#include "Lamp.h"
#include <vector>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#x); return 1; } } while(0)

int main() {
    for (int w : {135,180}) {
        int h=w*240/135;
        lava::Lamp p,q;
        CHECK(!p.begin(0,0));
        CHECK(p.begin(w,h) && q.begin(w,h));
        p.stir(); q.stir();
        for (int t=0;t<1800;t+=50) p.update(50);
        for (int t=0;t<1800;t+=25) q.update(25);
        std::vector<uint16_t> a(w*h),b(w*h),guard(w*h+2,1234);
        p.composeRows(0,h,a.data());
        q.composeRows(0,h,b.data());
        CHECK(a==b);
        for (int y=0;y<h;y+=7)
            p.composeRows(y,h-y<7?h-y:7,guard.data()+1+y*w,true);
        CHECK(guard.front()==1234 && guard.back()==1234);
        for (int i=0;i<w*h;i++) CHECK(guard[i+1]==uint16_t((a[i]<<8)|(a[i]>>8)));
        for (int i=1;i<=3;i++) {
            p.nextTheme(); p.update(0);
            p.composeRows(0,h,b.data());
            CHECK((a==b)==(i==3));
        }
        p.togglePause();
        p.update(0);
        p.composeRows(0,h,a.data()); // The status lamp turns amber on pause.
        p.update(1000);
        p.composeRows(0,h,b.data());
        CHECK(a==b);
        p.togglePause();
        p.tilt(.9f,.2f);
        p.update(1000); q.update(1000);
        p.composeRows(0,h,a.data());
        q.composeRows(0,h,b.data());
        CHECK(a!=b);
        for (int i=0;i<60;i++) {
            p.tilt(i%2?-1.f:1.f,i%3?-1.f:1.f);
            p.stir(); p.update(500);
            CHECK(p.bounded());
        }
    }
}
