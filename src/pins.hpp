#pragma once

// Filter Wheel TMC2209 Driver Pins (E1 port on MKS Gen L v2.1)
#ifndef FILTERWHEEL_STEP_PIN
    #define FILTERWHEEL_STEP_PIN 54  // STEP
#endif
#ifndef FILTERWHEEL_DIR_PIN
    #define FILTERWHEEL_DIR_PIN 55  // DIR
#endif
#ifndef FILTERWHEEL_EN_PIN
    #define FILTERWHEEL_EN_PIN 38  // Enable
#endif
#ifndef FILTERWHEEL_DIAG_PIN
    #define FILTERWHEEL_DIAG_PIN 3  // Diagnostic (optional)
#endif
// TMC2209 UART pins (can be shared across multiple drivers)
#ifndef FILTERWHEEL_SERIAL_PORT_TX
    #define FILTERWHEEL_SERIAL_PORT_TX 40  // SoftwareSerial TX port
#endif
#ifndef FILTERWHEEL_SERIAL_PORT_RX
    #define FILTERWHEEL_SERIAL_PORT_RX 63  // SoftwareSerial RX port
#endif
#ifndef FILTERWHEEL_DRIVER_ADDRESS
    #define FILTERWHEEL_DRIVER_ADDRESS 0b00  // TMC2209 UART address
#endif