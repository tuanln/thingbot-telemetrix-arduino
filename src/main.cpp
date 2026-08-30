/*
  ThingBot Telemetrix Arduino — Telemetrix serial protocol entry point.
  Copyright (c) 2026 ThingEdu. All rights reserved.
  Based on Telemetrix4Arduino Library (Alan Yorinks).

  ThingBot-specific hardware operations (DC, servo, buzzer, LED) live in
  the companion library at lib/ThingBotTelemetrixArduino/. This file
  contains only:
    * Telemetrix command parsing + serial loop.
    * Generic GPIO read/write/setPinMode/are_you_there.
    * DHT temperature/humidity sensor scanning.
    * Wrappers that decode command_buffer and dispatch to the lib.
*/

#include <Arduino.h>
#include <DHT.h>

#include "ThingBotTelemetrixArduino.h"

#define ARDUINO_ID 1

#define SPI_ENABLED 1
#define I2C_ENABLED 1
#define DHT_ENABLED 1
#define THINGBOT_EXTENDED 1

#ifdef I2C_ENABLED
#include <Wire.h>
#endif

#ifdef SPI_ENABLED
#include <SPI.h>
#endif

#ifdef DHT_ENABLED
#define DHT_PIN_MODE 0x11
#define DHT_TYPE_11 11
#define DHT_TYPE_22 22
#endif

// ── ThingBot library instance ──
#ifdef THINGBOT_EXTENDED
static ThingBotTelemetrixArduino thingbot;
#endif

// Command index (matches command_table index)
#define SERIAL_LOOP_BACK 0
#define SET_PIN_MODE 1
#define DIGITAL_WRITE 2
#define DIGITAL_READ 3
#define ANALOG_WRITE 4
#define ANALOG_READ 5
#define ARE_YOU_THERE 6

#define DC_WRITE 7
#define SERVO_WRITE 8
#define BUZZER_WRITE 9
#define LED_WRITE 10

extern void serial_loopback();
extern void set_pin_mode();
extern void digital_write();
extern void digital_read();
extern void analog_write();
extern void analog_read();
extern void are_you_there();

#ifdef THINGBOT_EXTENDED
extern void control_dc();
extern void control_servo();
extern void control_buzzer();
extern void control_led();
#endif

// Report types
#define DIGITAL_REPORT DIGITAL_WRITE
#define ANALOG_REPORT ANALOG_WRITE
#define I_AM_HERE 6
#define DHT_REPORT 11
#define THINGBOT_SW_REPORT 12

#define DEBUG_PRINT 99

#define MAX_COMMAND_LENGTH 30
struct command_descriptor {
    void (*command_func)();
};

command_descriptor command_table[] = {
    &serial_loopback,       // 0
    &set_pin_mode,          // 1
    &digital_write,
    &digital_read,
    &analog_write,
    &analog_read,
    &are_you_there,
    #ifdef THINGBOT_EXTENDED
    &control_dc,
    &control_servo,
    &control_buzzer,
    &control_led
    #endif
};

byte command_buffer[MAX_COMMAND_LENGTH];

void send_debug_info(byte id, int value) {
    byte debug_buffer[5] = {(byte)4, (byte)DEBUG_PRINT, 0, 0, 0 };
    debug_buffer[2] = id;
    debug_buffer[3] = highByte(value);
    debug_buffer[4] = lowByte(value);
    Serial.write(debug_buffer, 5);
}

void get_next_command() {
    byte command;
    byte packet_length;
    command_descriptor command_entry;

    // clear the command buffer
    memset(command_buffer, 0, sizeof(command_buffer));

    // if there is no command waiting, then return
    if (!Serial.available()) {
        return;
    }
    // get the packet length
    packet_length = (byte)Serial.read();

    while (!Serial.available()) {
        delay(1);
    }

    // get the command byte
    command = (byte)Serial.read();

    command_entry = command_table[command];

    if (packet_length > 1) {
        // get the data for that command
        for (int i = 0; i < packet_length - 1; i++) {
            while (not Serial.available()) {
                delay(1);
            }
            command_buffer[i] = (byte)Serial.read();
        }
    }
    // call the command function
    command_entry.command_func();
}

#define MAX_DIGITAL_PINS_SUPPORTED 100
#define MAX_ANALOG_PINS_SUPPORTED 16

unsigned long current_millis;
unsigned long analog_previous_millis = 0;
unsigned long dht_previous_millis = 0;
uint8_t analog_sampling_interval = 19;
uint16_t dht_read_interval = 3000;  // milliseconds for accurate DHT readings

struct pin_descriptor {
    byte pin_number;
    byte pin_mode;
    bool reporting_enabled;
    int last_value;
    int differential;
};
#define AT_MODE_NOT_SET 0xFF
pin_descriptor the_digital_pins[MAX_DIGITAL_PINS_SUPPORTED];
pin_descriptor the_analog_pins[MAX_ANALOG_PINS_SUPPORTED];

// DHT sensor structure
struct dht_sensor {
    DHT* dht_instance;
    byte dht_type;
};
dht_sensor dht_sensors[MAX_DIGITAL_PINS_SUPPORTED];

// ── Generic Telemetrix command handlers ──

void serial_loopback() {
    byte loop_back_buffer[3] = {2, (byte)SERIAL_LOOP_BACK, command_buffer[0] };
    Serial.write(loop_back_buffer, 3);
}

void set_pin_mode() {
    byte pin;
    byte mode;
    pin = command_buffer[0];
    mode = command_buffer[1];

    switch (mode) {
        case INPUT:
            the_digital_pins[pin].pin_mode = mode;
            the_digital_pins[pin].reporting_enabled = command_buffer[2];
            pinMode(pin, INPUT);
            break;
        case INPUT_PULLUP:
            the_digital_pins[pin].pin_mode = mode;
            the_digital_pins[pin].reporting_enabled = command_buffer[2];
            pinMode(pin, INPUT_PULLUP);
            break;
        case OUTPUT:
            the_digital_pins[pin].pin_mode = mode;
            pinMode(pin, OUTPUT);
            break;
        case DHT_PIN_MODE:
            dht_sensors[pin].dht_type = command_buffer[2];
            if (dht_sensors[pin].dht_type == DHT_TYPE_11) {
                dht_sensors[pin].dht_instance = new DHT(pin, DHT11);
            } else if (dht_sensors[pin].dht_type == DHT_TYPE_22) {
                dht_sensors[pin].dht_instance = new DHT(pin, DHT22);
            }
            dht_sensors[pin].dht_instance->begin();
            the_digital_pins[pin].pin_mode = DHT_REPORT;
            break;
        default:
            break;
    }
}

void digital_write() {
    byte pin = command_buffer[0];
    byte value = command_buffer[1];
    digitalWrite(pin, value);
}

void analog_write() {
    byte pin = command_buffer[0];
    unsigned int value = (command_buffer[1] << 8) + command_buffer[2];
    analogWrite(pin, value);
}

void digital_read() {
    byte pin = command_buffer[0];
    byte value = digitalRead(pin);
    (void)value;  // result currently unused; reporting via scan loop
}

void analog_read() {
    byte pin = command_buffer[0];
    int value = analogRead(pin);
    (void)value;
}

// ── ThingBot wrappers (decode command_buffer → delegate to library) ──

#ifdef THINGBOT_EXTENDED
void control_dc() {
    // command_buffer[1] is a two's-complement signed speed (-100..100).
    thingbot.controlDc(command_buffer[0],
                       tbmath::decodeSpeedByte(command_buffer[1]));
}

void control_servo() {
    thingbot.controlServo(command_buffer[0], command_buffer[1]);
}

void control_buzzer() {
    thingbot.controlBuzzer(command_buffer[0]);
}

void control_led() {
    thingbot.controlLed(command_buffer[0], command_buffer[1]);
}
#endif

void are_you_there() {
    byte report_message[3] = {2, I_AM_HERE, ARDUINO_ID};
    Serial.write(report_message, 3);
}

// ── Setup ──

void init_pin_structures() {
    for (byte i = 0; i < MAX_DIGITAL_PINS_SUPPORTED; i++) {
        the_digital_pins[i].pin_number = i;
        the_digital_pins[i].pin_mode = AT_MODE_NOT_SET;
        the_digital_pins[i].reporting_enabled = false;
        the_digital_pins[i].last_value = 0;
    }

    for (byte i = 0; i < MAX_ANALOG_PINS_SUPPORTED; i++) {
        the_analog_pins[i].pin_number = i;
        the_analog_pins[i].pin_mode = AT_MODE_NOT_SET;
        the_analog_pins[i].reporting_enabled = false;
        the_analog_pins[i].last_value = 0;
        the_analog_pins[i].differential = 0;
    }
}

// ── Scan loops ──

void scan_digital_inputs() {
    byte value;
    byte input_message[4] = {3, DIGITAL_REPORT, 0, 0};

    for (int i = 0; i < MAX_DIGITAL_PINS_SUPPORTED; i++) {
        #ifdef THINGBOT_EXTENDED
        if (i == ThingBotTelemetrixArduino::SW_PIN) {
            // Onboard switch — report state change with dedicated report id.
            value = (byte)digitalRead(ThingBotTelemetrixArduino::SW_PIN);
            if (value != the_digital_pins[ThingBotTelemetrixArduino::SW_PIN].last_value) {
                the_digital_pins[ThingBotTelemetrixArduino::SW_PIN].last_value = value;
                input_message[1] = (byte)THINGBOT_SW_REPORT;
                input_message[2] = (byte)ThingBotTelemetrixArduino::SW_PIN;
                input_message[3] = value;
                Serial.write(input_message, 4);
            }
            continue;
        }
        #endif

        if (the_digital_pins[i].pin_mode == INPUT ||
            the_digital_pins[i].pin_mode == INPUT_PULLUP) {
            if (the_digital_pins[i].reporting_enabled) {
                value = (byte)digitalRead(the_digital_pins[i].pin_number);
                if (value != the_digital_pins[i].last_value) {
                    the_digital_pins[i].last_value = value;
                    input_message[1] = DIGITAL_REPORT;
                    input_message[2] = (byte)i;
                    input_message[3] = value;
                    Serial.write(input_message, 4);
                }
            }
        }
    }
}

void scan_analog_inputs() {
    int value;
    byte input_message[5] = {4, ANALOG_REPORT, 0, 0, 0};

    if (current_millis - analog_previous_millis > analog_sampling_interval) {
        analog_previous_millis += analog_sampling_interval;

        for (int i = 0; i < MAX_ANALOG_PINS_SUPPORTED; i++) {
            if (the_analog_pins[i].pin_mode == ANALOG) {
                if (the_analog_pins[i].reporting_enabled) {
                    value = analogRead(the_analog_pins[i].pin_number);
                    if (value != the_analog_pins[i].last_value) {
                        the_analog_pins[i].last_value = value;
                        input_message[2] = (byte)i;
                        input_message[3] = highByte(value);
                        input_message[4] = lowByte(value);
                        Serial.write(input_message, 5);
                        delay(1);
                    }
                }
            }
        }
    }
}

void scan_dht_inputs() {
    float h;
    float t;
    byte input_message[7] = {6, DHT_REPORT, 0, 0, 0, 0, 0};

    if (current_millis - dht_previous_millis > dht_read_interval) {
        dht_previous_millis += dht_read_interval;
        for (int i = 0; i < MAX_DIGITAL_PINS_SUPPORTED; i++) {
            if (the_digital_pins[i].pin_mode == DHT_REPORT) {
                h = dht_sensors[i].dht_instance->readHumidity();
                t = dht_sensors[i].dht_instance->readTemperature();

                input_message[2] = (byte)i;
                input_message[3] = highByte((int)(h * 100));
                input_message[4] = lowByte((int)(h * 100));
                input_message[5] = highByte((int)(t * 100));
                input_message[6] = lowByte((int)(t * 100));
                Serial.write(input_message, 7);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    init_pin_structures();
    #ifdef THINGBOT_EXTENDED
    thingbot.begin();
    thingbot.setupSwInput();
    // Mark SW pin as INPUT_PULLUP in the descriptor table so the scanner
    // treats it correctly. (setupSwInput() handles the hardware pinMode.)
    the_digital_pins[ThingBotTelemetrixArduino::SW_PIN].pin_mode = INPUT_PULLUP;
    the_digital_pins[ThingBotTelemetrixArduino::SW_PIN].reporting_enabled = true;
    #endif
}

void loop() {
    current_millis = millis();
    get_next_command();
    scan_digital_inputs();
    scan_analog_inputs();
    scan_dht_inputs();
}
