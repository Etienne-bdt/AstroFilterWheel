#pragma once

#include <Arduino.h>
#include <TMCStepper.h>
#include <AccelStepper.h>
#include "pins.hpp"
#include "config.hpp"

class FilterWheel {
public:
    FilterWheel();
    
    // Initialization
    void begin();
    
    // Motion control
    void moveToSlot(uint8_t slot);
    void halt();  // Emergency stop - halt immediately and disable motor
    void update();  // Call this in loop() to process movement
    
    // Position queries
    uint8_t getCurrentSlot();
    bool isMoving();
    
    // Position control/calibration
    void setCurrentSlot(uint8_t slot);
    
    // Speed configuration
    void setMaxSpeed(float speed);
    void setAcceleration(float acceleration);
    float getMaxSpeed();
    
    // Steps per slot configuration
    void setStepsPerSlot(long steps);
    long getStepsPerSlot();
    
    // EEPROM persistence
    void savePositionToEEPROM();
    void loadPositionFromEEPROM();
    
    // Info
    uint8_t getSlotCount();
    uint32_t getDiagnostics();  // Get TMC2209 GSTAT for diagnostics
    
private:
    TMC2209Stepper* driver;
    AccelStepper* stepper;
    
    uint8_t currentSlot;
    bool wasMoving;  // Track previous moving state for EEPROM save trigger
    long stepsPerSlot;  // Tunable steps between adjacent filters
    
    float maxSpeed;
    float acceleration;
    
    // Helper functions
    long slotToSteps(uint8_t slot);
    uint8_t stepsToSlot(long steps);
    uint16_t calculateChecksum16(uint8_t slot, long steps);
};
