#pragma once

#include <stdint.h>

class Pantographs {
public:
    enum class Phase : uint8_t { Idle, Initializing, Lowering, Pause, Raising };
    static constexpr uint8_t systemMask(bool poland) { return poland ? 0x06 : 0x09; }
    static constexpr uint8_t saMask(unsigned sa) { return 1U << (sa - 1); }
    static constexpr uint16_t pauseMs = 500;

    bool poland = false;
    bool automatic = true;
    uint16_t travelMs = 4000;

    uint8_t position() const { return current; }
    uint8_t target() const { return requested; }
    Phase phase() const { return motion; }
    bool busy() const { return motion != Phase::Idle; }
    bool deferred() const { return reversePending; }

    void initialize(uint32_t now) {
        begin(Phase::Initializing, 0, now);
    }

    bool individual(unsigned sa, bool up, bool stopped, uint32_t now) {
        if (sa < 1 || sa > 4 || !(systemMask(poland) & saMask(sa)) || !stopped || busy())
            return false;
        reversePending = false;
        move(up ? current | saMask(sa) : current & ~saMask(sa), now);
        return true;
    }

    void lowerAll(uint32_t now) {
        reversePending = false;
        requested = 0;
        if (motion == Phase::Initializing) return;
        if (motion == Phase::Pause) return;
        if (motion == Phase::Lowering && destination == 0) return;
        if (busy() || current) begin(Phase::Lowering, 0, now);
    }

    void setAutomatic(bool enabled) {
        automatic = enabled;
        reversePending = false;
    }

    void directionChanged() {
        if (automatic && requested && requested != systemMask(poland))
            reversePending = !reversePending;
    }

    template<class Output>
    void tick(uint32_t now, bool stopped, Output output) {
        if (motion == Phase::Idle && stopped && reversePending) {
            reversePending = false;
            if (current && current != systemMask(poland))
                move(systemMask(poland) ^ current, now);
        }
        if (motion == Phase::Idle) return;
        const uint32_t elapsed = now - started;
        if (motion == Phase::Pause) {
            if (elapsed < pauseMs) return;
            if (requested == current) motion = Phase::Idle;
            else begin(Phase::Raising, requested, now);
            return;
        }
        const uint16_t duration = travelMs;
        output(destination, elapsed < duration ? elapsed : duration, duration);
        if (elapsed < duration) return;
        current = destination;
        if (motion == Phase::Lowering || motion == Phase::Initializing)
            begin(Phase::Pause, current, now);
        else motion = Phase::Idle;
    }

private:
    uint8_t current = 0, requested = 0, destination = 0;
    bool reversePending = false;
    Phase motion = Phase::Idle;
    uint32_t started = 0;

    void begin(Phase next, uint8_t mask, uint32_t now) {
        motion = next;
        destination = mask;
        started = now;
    }

    void move(uint8_t mask, uint32_t now) {
        requested = mask;
        if (current & ~mask) begin(Phase::Lowering, current & mask, now);
        else if (mask != current) begin(Phase::Raising, mask, now);
    }
};
