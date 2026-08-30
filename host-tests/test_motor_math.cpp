// Host tests for the pure DC-motor math — no Arduino, no PCA9685, no board.
//
// Build & run:  make -C host-tests
//
// Regression target: the DC_WRITE wire byte used to be read as uint8_t, so
// `if (speed >= 0)` was always true and reverse was unreachable. These tests
// pin down the signed contract shared with the Python side
// (neoclaw.hardware.telemetrix_backend.encode_speed_byte).
#include <cassert>
#include <cstdio>

#include "../lib/ThingBotTelemetrixArduino/ThingBotMotorMath.h"

using namespace tbmath;

static void test_forward_drives_channel_a_only() {
    MotorDuty d = motorDuty(100);
    assert(d.a == 4095);
    assert(d.b == 0);
}

static void test_reverse_drives_channel_b_only() {
    MotorDuty d = motorDuty(-100);
    assert(d.a == 0);
    assert(d.b == 4095);
}

static void test_reverse_half_speed_uses_magnitude() {
    MotorDuty d = motorDuty(-50);
    assert(d.a == 0);
    assert(d.b == 2047);
}

static void test_zero_stops_both_channels() {
    MotorDuty d = motorDuty(0);
    assert(d.a == 0);
    assert(d.b == 0);
}

static void test_wire_byte_decodes_to_signed_speed() {
    // Python sends two's complement: -60 travels as 196.
    assert(decodeSpeedByte(196) == -60);
    assert(decodeSpeedByte(60) == 60);
    assert(decodeSpeedByte(0) == 0);
    assert(decodeSpeedByte(156) == -100);
}

static void test_duty_never_exceeds_twelve_bit_range() {
    // A garbled byte must not become an out-of-range PCA9685 duty.
    for (int raw = 0; raw <= 255; ++raw) {
        MotorDuty d = motorDuty(decodeSpeedByte((uint8_t)raw));
        assert(d.a <= 4095);
        assert(d.b <= 4095);
    }
}

static void test_only_one_channel_is_ever_energised() {
    for (int raw = 0; raw <= 255; ++raw) {
        MotorDuty d = motorDuty(decodeSpeedByte((uint8_t)raw));
        assert(d.a == 0 || d.b == 0);
    }
}

int main() {
    test_forward_drives_channel_a_only();
    test_reverse_drives_channel_b_only();
    test_reverse_half_speed_uses_magnitude();
    test_zero_stops_both_channels();
    test_wire_byte_decodes_to_signed_speed();
    test_duty_never_exceeds_twelve_bit_range();
    test_only_one_channel_is_ever_energised();
    printf("host-tests: 7 passed\n");
    return 0;
}
