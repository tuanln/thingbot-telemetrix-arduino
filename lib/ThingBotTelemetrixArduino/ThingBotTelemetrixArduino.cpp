/*
  ThingBot Telemetrix Arduino Library — implementation.

  Behaviour-preserving extraction from main.cpp (B2 refactor, 2026-05-19).
  Functional logic is identical to the prior inline implementation; the
  only difference is encapsulation into a class.
*/
#include "ThingBotTelemetrixArduino.h"

void ThingBotTelemetrixArduino::begin() {
    pwm_.begin();
    pwm_.setPWMFreq(60);  // Analog servos run at ~60 Hz updates.
    delay(10);
}

void ThingBotTelemetrixArduino::setupSwInput() {
    pinMode(SW_PIN, INPUT_PULLUP);
}

void ThingBotTelemetrixArduino::controlDc(uint8_t motor, uint8_t speed) {
    // NOTE: original code declared `byte speed` then tested `if (speed >= 0)`
    // which is always true for unsigned. The negative-direction branch is
    // unreachable. Preserved here intentionally for behavioural parity —
    // see PROTOCOL-BUG note in the header.
    switch (motor) {
        case M1:
            if (speed >= 0) {
                pwm_.setPWM(M1_A, 0, mapSpeedToPwm(speed));
                pwm_.setPWM(M1_B, 0, 0);
            } else {
                pwm_.setPWM(M1_A, 0, 0);
                pwm_.setPWM(M1_B, 0, mapSpeedToPwm(-speed));
            }
            break;
        case M2:
            if (speed >= 0) {
                pwm_.setPWM(M2_A, 0, mapSpeedToPwm(speed));
                pwm_.setPWM(M2_B, 0, 0);
            } else {
                pwm_.setPWM(M2_A, 0, 0);
                pwm_.setPWM(M2_B, 0, mapSpeedToPwm(-speed));
            }
            break;
        case M3:
            if (speed >= 0) {
                pwm_.setPWM(M3_A, 0, mapSpeedToPwm(speed));
                pwm_.setPWM(M3_B, 0, 0);
            } else {
                pwm_.setPWM(M3_A, 0, 0);
                pwm_.setPWM(M3_B, 0, mapSpeedToPwm(-speed));
            }
            break;
        case M4:
            if (speed >= 0) {
                pwm_.setPWM(M4_A, 0, mapSpeedToPwm(speed));
                pwm_.setPWM(M4_B, 0, 0);
            } else {
                pwm_.setPWM(M4_A, 0, 0);
                pwm_.setPWM(M4_B, 0, mapSpeedToPwm(-speed));
            }
            break;
    }
}

void ThingBotTelemetrixArduino::controlServo(uint8_t servo, uint8_t angle) {
    switch (servo) {
        case S1: pwm_.setPWM(SERVO_1, 0, mapAngleToPwm(angle)); break;
        case S2: pwm_.setPWM(SERVO_2, 0, mapAngleToPwm(angle)); break;
        case S3: pwm_.setPWM(SERVO_3, 0, mapAngleToPwm(angle)); break;
        case S4: pwm_.setPWM(SERVO_4, 0, mapAngleToPwm(angle)); break;
        case S5: pwm_.setPWM(SERVO_5, 0, mapAngleToPwm(angle)); break;
    }
}

void ThingBotTelemetrixArduino::controlBuzzer(uint8_t frequency) {
    if (frequency == 0) {
        pwm_.setPWM(BUZZER, 0, 0);
    } else {
        pwm_.setPWM(BUZZER, 0, mapSpeedToPwm(frequency));
    }
}

void ThingBotTelemetrixArduino::controlLed(uint8_t led, uint8_t state) {
    switch (led) {
        case 1:
            pwm_.setPWM(LED_1, 0, state ? mapSpeedToPwm(100) : 0);
            break;
        case 2:
            pwm_.setPWM(LED_2, 0, state ? mapSpeedToPwm(100) : 0);
            break;
    }
}

uint16_t ThingBotTelemetrixArduino::mapSpeedToPwm(int value) {
    return (uint16_t)map(value, 0, 100, 0, 4095);
}

uint16_t ThingBotTelemetrixArduino::mapAngleToPwm(int angle) {
    return (uint16_t)map(angle, 0, 180, 150, 600);
}
