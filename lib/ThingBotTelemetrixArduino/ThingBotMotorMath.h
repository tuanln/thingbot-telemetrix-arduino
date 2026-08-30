/*
  ThingBot DC-motor math — pure, dependency-free, host-testable.

  Kept free of <Arduino.h> and the Adafruit driver on purpose so the
  direction logic can be tested on a laptop (see host-tests/).

  Wire contract (shared with Python — see
  neoclaw/hardware/telemetrix_backend.py::encode_speed_byte):
    DC_WRITE payload is [motor, speed_byte]; speed_byte is the
    two's-complement encoding of a signed speed in -100..100.
    Values 0..100 encode to themselves, so forward motion is unchanged
    from the pre-2026-05 protocol.
*/
#ifndef THINGBOTMOTORMATH_H
#define THINGBOTMOTORMATH_H

#include <stdint.h>

namespace tbmath {

// Duty cycle for each half of a motor's H-bridge pair (PCA9685, 12-bit).
struct MotorDuty {
    uint16_t a;
    uint16_t b;
};

// Decode the wire byte back into a signed speed. This is the fix for the
// original PROTOCOL-BUG: reading the byte as unsigned made `speed >= 0`
// always true, so the reverse branch was dead code.
inline int8_t decodeSpeedByte(uint8_t raw) {
    return (int8_t)(raw > 127 ? (int)raw - 256 : (int)raw);
}

// Map a speed magnitude 0..100 onto a 12-bit duty cycle, clamping first so a
// garbled byte can never produce an out-of-range PCA9685 value.
inline uint16_t speedToDuty(int magnitude) {
    if (magnitude <= 0) {
        return 0;
    }
    if (magnitude > 100) {
        magnitude = 100;
    }
    return (uint16_t)((long)magnitude * 4095 / 100);
}

// Direction logic: positive speed energises channel A, negative energises
// channel B, zero stops both. Exactly one channel is ever driven.
inline MotorDuty motorDuty(int8_t speed) {
    if (speed >= 0) {
        return MotorDuty{speedToDuty(speed), 0};
    }
    return MotorDuty{0, speedToDuty(-(int)speed)};
}

}  // namespace tbmath

#endif  // THINGBOTMOTORMATH_H
