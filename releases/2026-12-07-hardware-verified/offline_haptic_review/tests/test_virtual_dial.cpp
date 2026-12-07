#include "virtual_dial.h"
#include <cassert>
#include <limits>
#include <iostream>
#include <random>
using preview::VirtualDial;
int main() {
    VirtualDial d;
    assert(d.status().desired == 0);
    assert(d.profile(25).profile == 25);
    assert(d.rotate(1).desired == 25);
    assert(d.status().applied == 0);
    assert(d.profile(10).label == "PREVIEW_PROFILE_BLOCKED");
    assert(d.apply().applied == 25);
    assert(d.rotate(100).desired == 100);
    assert(d.rotate(1).label == "PREVIEW_LOGICAL_LIMIT");
    assert(d.rotate(-1).desired == 75);
    assert(d.apply().applied == 75);
    assert(d.link(false).applied == -1);
    assert(d.rotate(1).label == "PREVIEW_INPUT_BLOCKED");
    assert(d.sync(50).label == "PREVIEW_SYNC_BLOCKED");
    assert(d.link(true).label == "PREVIEW_SYNC_REQUIRED");
    assert(d.apply().label == "PREVIEW_APPLY_BLOCKED");
    assert(d.sync(50).applied == 50);
    assert(d.sensor(false).label == "PREVIEW_SENSOR_LOST");
    assert(d.angle(90).label == "PREVIEW_INPUT_BLOCKED");
    assert(d.sensor(true).label == "PREVIEW_SENSOR_RESTORED");
    assert(d.angle(359).label == "PREVIEW_NO_CHANGE");
    assert(d.angle(29).desired == 75);
    assert(d.apply().applied == 75);
    assert(d.angle(209).label == "PREVIEW_INVALID_ANGLE");
    assert(d.angle(std::numeric_limits<double>::quiet_NaN()).label == "PREVIEW_INVALID_ANGLE");
    assert(d.angle(-1).label == "PREVIEW_INVALID_ANGLE");
    assert(d.sync(101).label == "PREVIEW_INVALID_VALUE");
    assert(d.profile(2).label == "PREVIEW_INVALID_PROFILE");
    for (int step : {1, 10, 25}) {
        for (int v = 0; v <= 100; ++v) {
            VirtualDial p; p.sync(v); p.profile(step);
            const int up = p.rotate(1).desired;
            assert(up == std::min(100, (v / step + 1) * step));
            p.sync(v);
            const int down = p.rotate(-1).desired;
            assert(down == std::max(0, ((v + step - 1) / step - 1) * step));
        }
    }
    std::mt19937 rng(2026); VirtualDial p;
    for (int i=0; i<10000; ++i) {
        switch (rng()%7) {
            case 0: p.rotate(int(rng()%201)-100); break;
            case 1: p.angle(double(rng()%36000)/100); break;
            case 2: p.apply(); break;
            case 3: p.link(rng()%2); break;
            case 4: p.sensor(rng()%2); break;
            case 5: p.sync(int(rng()%101)); break;
            case 6: p.profile(1); break;
        }
        const auto o=p.status();
        assert(o.desired >=0 && o.desired <=100);
        assert(o.applied >=-1 && o.applied <=100);
        assert(o.synchronized == (o.applied >=0));
        if (!o.link) assert(!o.synchronized);
    }
    std::cout << "PASS: synthetic preview, 606 profile/direction cases, 10000 seeded state transitions\n";
}
