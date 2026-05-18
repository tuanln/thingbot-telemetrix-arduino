/*
  ThingBot Telemetrix Arduino Library — public interface.

  Wraps an Adafruit_PWMServoDriver (PCA9685) and exposes the four
  ThingBot-specific operations (DC motor, servo, buzzer, LED) as a
  reusable C++ class. The PCA9685 channel map matches the physical
  ThingBot v1 board; if your board differs, edit the static constants
  below.

  Usage (from main.cpp):

      #include "ThingBotTelemetrixArduino.h"
      static ThingBotTelemetrixArduino tb;

      void setup() {
          ...
          tb.begin();
          tb.setupSwInput();
      }

      // Telemetrix wrapper reading command_buffer:
      void control_dc() {
          tb.controlDc(command_buffer[0], command_buffer[1]);
      }
*/
#ifndef THINGBOTTELEMETRIXARDUINO_H
#define THINGBOTTELEMETRIXARDUINO_H

#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>

class ThingBotTelemetrixArduino {
public:
    // Motor IDs (used in controlDc) — 1-based per ThingBot protocol.
    static constexpr uint8_t M1 = 1;
    static constexpr uint8_t M2 = 2;
    static constexpr uint8_t M3 = 3;
    static constexpr uint8_t M4 = 4;

    // Servo IDs (used in controlServo) — 1-based.
    static constexpr uint8_t S1 = 1;
    static constexpr uint8_t S2 = 2;
    static constexpr uint8_t S3 = 3;
    static constexpr uint8_t S4 = 4;
    static constexpr uint8_t S5 = 5;

    // ESP32-C3 GPIO for the onboard SW3 switch (INPUT_PULLUP).
    // Exposed as a public constant so main.cpp can route it through the
    // generic digital-input scanner.
    static constexpr uint8_t SW_PIN = 3;

    // Initialize the PCA9685 driver (call from setup()).
    void begin();

    // Initialize the onboard switch as INPUT_PULLUP. main.cpp keeps its
    // own pin_descriptor table — this just sets the hardware pinMode.
    void setupSwInput();

    // Drive a DC motor. speed is interpreted by the original ThingBot
    // protocol as a byte (0–255); the unsigned `>= 0` comparison below
    // mirrors the original implementation. See PROTOCOL-BUG note below.
    void controlDc(uint8_t motor, uint8_t speed);

    // Drive a servo to an angle 0..180°. Mapped to PCA9685 pulse 150..600.
    void controlServo(uint8_t servo, uint8_t angle);

    // Drive the buzzer. frequency=0 silences. Non-zero values are mapped
    // via mapSpeedToPwm (0..100 → 0..4095 duty).
    void controlBuzzer(uint8_t frequency);

    // Drive an LED. led ∈ {1, 2}. state truthy → 100% brightness, 0 → off.
    void controlLed(uint8_t led, uint8_t state);

    // Pure helpers — also used by other firmware code (e.g. main.cpp
    // wrappers, future PWM extensions).
    static uint16_t mapSpeedToPwm(int value);
    static uint16_t mapAngleToPwm(int angle);

private:
    Adafruit_PWMServoDriver pwm_;

    // PCA9685 channel map for ThingBot v1.
    // Two channels per DC motor (A/B for direction control).
    static constexpr uint8_t M1_A = 2, M1_B = 3;
    static constexpr uint8_t M2_A = 4, M2_B = 5;
    static constexpr uint8_t M3_A = 7, M3_B = 8;
    static constexpr uint8_t M4_A = 1, M4_B = 0;

    // Servos.
    static constexpr uint8_t SERVO_1 = 12;
    static constexpr uint8_t SERVO_2 = 11;
    static constexpr uint8_t SERVO_3 = 10;
    static constexpr uint8_t SERVO_4 = 9;
    static constexpr uint8_t SERVO_5 = 8;   // NOTE: collides with M3_B!

    // Feedback.
    static constexpr uint8_t BUZZER = 14;
    static constexpr uint8_t LED_1 = 15;
    static constexpr uint8_t LED_2 = 13;
};

// PROTOCOL-BUG (preserved from upstream, B2 refactor 2026-05-19):
//   controlDc reads `speed` as uint8_t, then does `if (speed >= 0)` which
//   is always true — the negative-direction branch is unreachable. To
//   support reverse, change the wire format on both Arduino and Python
//   sides to send int8_t. Track in Milestone B follow-up.

#endif  // THINGBOTTELEMETRIXARDUINO_H
