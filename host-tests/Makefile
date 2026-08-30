# Host tests — pure C++, no Arduino toolchain, no board required.
CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -O1

all: run

run: build/test_motor_math
	./build/test_motor_math

build/test_motor_math: test_motor_math.cpp ../lib/ThingBotTelemetrixArduino/ThingBotMotorMath.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ test_motor_math.cpp

clean:
	rm -rf build

.PHONY: all run clean
