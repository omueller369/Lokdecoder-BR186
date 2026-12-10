#include "../firmware/BR186_085_Stromsystem/Pantographs.h"

#include <cassert>
#include <initializer_list>
#include <limits>

using Phase = Pantographs::Phase;
const auto ignore = [](uint8_t, uint16_t, uint16_t) {};

void exerciseSystem(bool poland) {
    Pantographs p;
    p.poland = poland;
    const unsigned first = poland ? 2 : 1;
    const unsigned second = poland ? 3 : 4;
    const uint8_t a = p.saMask(first), b = p.saMask(second), pair = a | b;

    for (unsigned sa = 0; sa <= 5; ++sa)
        if (sa != first && sa != second) assert(!p.individual(sa, true, true, 0));
    assert(!p.individual(first, true, false, 0));
    assert(p.individual(first, true, true, 0));
    assert(!p.individual(second, true, true, 1));
    p.tick(3999, true, ignore);
    assert(p.phase() == Phase::Raising && p.position() == 0);
    p.tick(4000, true, ignore);
    assert(p.position() == a);

    p.directionChanged();
    p.tick(8000, false, ignore);
    assert(p.deferred() && !p.busy() && p.position() == a);
    p.tick(9000, true, [](uint8_t mask, uint16_t elapsed, uint16_t) {
        assert(mask == 0 && elapsed == 0);
    });
    p.tick(13000, true, ignore);
    assert(p.phase() == Phase::Pause && p.position() == 0);
    p.tick(13499, true, [](uint8_t, uint16_t, uint16_t) { assert(false); });
    p.tick(13500, true, ignore);
    assert(p.phase() == Phase::Raising);
    p.tick(17500, true, [b](uint8_t mask, uint16_t elapsed, uint16_t duration) {
        assert(mask == b && elapsed == duration);
    });
    assert(p.position() == b && !p.busy());

    assert(p.individual(first, true, true, 18000));
    p.tick(22000, true, ignore);
    assert(p.position() == pair);
    p.directionChanged();
    p.tick(22500, true, ignore);
    assert(p.position() == pair && !p.busy() && !p.deferred());

    assert(p.individual(second, false, true, 23000));
    p.tick(27000, true, ignore);
    p.tick(27500, true, ignore);
    assert(p.position() == a && !p.busy());
    p.directionChanged();
    p.directionChanged();
    p.tick(28000, true, ignore);
    assert(p.position() == a && !p.busy());
    p.setAutomatic(false);
    p.directionChanged();
    p.tick(29000, true, ignore);
    assert(p.position() == a && !p.busy());

    p.lowerAll(30000);
    p.tick(34000, true, ignore);
    p.tick(34500, true, ignore);
    assert(p.position() == 0 && p.target() == 0 && !p.busy());
    p.setAutomatic(true);
    p.directionChanged();
    p.tick(35000, true, ignore);
    assert(!p.busy() && !p.deferred());
}

int main() {
    for (bool poland : {false, true}) exerciseSystem(poland);

    Pantographs p;
    const uint32_t start = std::numeric_limits<uint32_t>::max() - 1500;
    p.initialize(start);
    assert(!p.individual(1, true, true, start + 1));
    p.tick(start + 4000, true, ignore);
    assert(p.phase() == Phase::Pause);
    p.tick(start + 4500, true, ignore);
    assert(p.individual(1, true, true, start + 4500));
    p.directionChanged();
    p.lowerAll(start + 4600);
    p.lowerAll(start + 4700);  // Repeated stop must not restart the timer.
    assert(!p.deferred());
    p.tick(start + 8600, true, ignore);
    p.tick(start + 9100, true, ignore);
    assert(p.position() == 0 && !p.busy());
}
