#include "../src/CommanderRig.h"
#include <cassert>
int main()
{
    CommanderRig r;
    r.toggle(true, false, false);
    r.toggle(true, true, false);
    assert(!r.active);
    r.toggle(false, true, false);
    for (int i = 0; i < 10; ++i) {
        r.toggle(true, true, false);
        r.toggle(true, true, false);
        assert(r.active);
        r.toggle(false, true, false);
        r.toggle(true, true, true);
        assert(!r.active && r.waitForRelease);
        r.toggle(false, true, false);
        assert(!r.waitForRelease);
    }
    r.toggle(true, true, false);
    r.toggle(false, false, false);
    assert(!r.active);
    r.pan(0.05f, 1, 0, 0, 0);
    assert(r.z < 0 && r.x == 0);
    r.pan(0.05f, 0, 1, 0, 0);
    assert(r.x > 0);
    for (int i=0;i<50;i++) r.pan(0,0,0,0,120);
    assert(r.distance == 12);
    for (int i=0;i<50;i++) r.pan(0,0,0,0,-120);
    assert(r.distance == 145);
    r.pan(0,0,0,100,0);
    assert(r.yaw == -0.5f);
}
