#pragma once

// Filter Wheel Motor Driver Configuration
#ifndef FILTERWHEEL_MOTOR_CURRENT
    #define FILTERWHEEL_MOTOR_CURRENT 1200  // in mA
#endif
#ifndef FILTERWHEEL_MICROSTEPS
    #define FILTERWHEEL_MICROSTEPS 8  // 1/6 microstepping
#endif

// Filter Wheel Mechanical Configuration
#ifndef FILTERWHEEL_SLOTS
    #define FILTERWHEEL_SLOTS 5  // Number of filter slots
#endif
#ifndef FILTERWHEEL_STEPS_PER_SLOT
    #define FILTERWHEEL_STEPS_PER_SLOT 2298  // Microsteps between adjacent filters (0x08FA hex)
#endif

// Filter Wheel Motion Configuration
#ifndef FILTERWHEEL_DEFAULT_SPEED
    #define FILTERWHEEL_DEFAULT_SPEED 200.0f  // Steps per second
#endif
#ifndef FILTERWHEEL_DEFAULT_ACCEL
    #define FILTERWHEEL_DEFAULT_ACCEL 100.0f  // Steps per second^2
#endif

// Filter Wheel EEPROM Configuration
#ifndef FILTERWHEEL_EEPROM_ADDR
    #define FILTERWHEEL_EEPROM_ADDR 0  // EEPROM address for position storage (uses 2 bytes: slot + checksum)
#endif
