#pragma once

#include <Arduino.h>

// Hardware only after checking both unloaded mechanisms and all six pulse widths.
// The checked-in build leaves both pins as inputs.
#ifndef BR186_SERVO_PWM
#define BR186_SERVO_PWM 0
#endif

class ServoOutput {
public:
    // Order: SA1 / neutral / SA2, then SA3 / neutral / SA4.
    uint16_t calibration[2][3] = {{1400, 1500, 1600}, {1400, 1500, 1600}};
    bool configured = false;

    bool active() const { return attached; }

    static bool valid(const uint16_t (&values)[2][3]) {
        for (const auto& row : values) {
            for (const auto value : row)
                if (value < 1000 || value > 2000) return false;
            if (!((row[0] < row[1] && row[1] < row[2]) ||
                  (row[0] > row[1] && row[1] > row[2]))) return false;
        }
        return true;
    }

    bool arm() {
        if (!BR186_SERVO_PWM || !configured || !valid(calibration) || attached) return false;
        if (!ledcAttach(pins[0], frequency, resolution)) return false;
        if (!ledcAttach(pins[1], frequency, resolution)) {
            ledcDetach(pins[0]);
            pinMode(pins[0], INPUT);
            return false;
        }
        attached = true;
        lastTarget = 0xff;
        // Operator has physically placed both unloaded rockers in neutral.
        for (unsigned i = 0; i < 2; ++i) {
            pulse[i] = calibration[i][1];
            if (!write(i, pulse[i])) {
                disarm();
                return false;
            }
        }
        return true;
    }

    void disarm() {
        if (!attached) return;
        for (const auto pin : pins) {
            ledcWrite(pin, 0);
            ledcDetach(pin);
            pinMode(pin, INPUT);
        }
        attached = false;
    }

    bool update(uint8_t target, uint16_t elapsed, uint16_t duration) {
        if (!attached) return true;
        // A new segment can interrupt a rise via "all down".
        if (target != lastTarget) {
            for (unsigned i = 0; i < 2; ++i) start[i] = pulse[i];
            lastTarget = target;
        }
        for (unsigned i = 0; i < 2; ++i) {
            const unsigned selection = target & (1U << (i * 2)) ? 0 :
                                       target & (2U << (i * 2)) ? 2 : 1;
            const int32_t delta = int32_t(calibration[i][selection]) - start[i];
            pulse[i] = start[i] + delta * elapsed / duration;
            if (!write(i, pulse[i])) {
                disarm();
                return false;
            }
        }
        return true;
    }

private:
    static constexpr uint8_t pins[2] = {32, 33};
    static constexpr uint32_t frequency = 50;
    static constexpr uint8_t resolution = 16;
    bool attached = false;
    uint8_t lastTarget = 0xff;
    uint16_t start[2] = {}, pulse[2] = {};

    static bool write(unsigned i, uint16_t microseconds) {
        return ledcWrite(pins[i], (uint32_t(microseconds) * (1UL << resolution) + 10000) / 20000);
    }
};
