#include "FilterWheel.hpp"
#include <SoftwareSerial.h>
#include <EEPROM.h>

// Create SoftwareSerial for TMC2209 UART communication
SoftwareSerial TMCSerial(FILTERWHEEL_SERIAL_PORT_RX, FILTERWHEEL_SERIAL_PORT_TX);

FilterWheel::FilterWheel() 
    : currentSlot(0),
      wasMoving(false),
      stepsPerSlot(FILTERWHEEL_STEPS_PER_SLOT),
      maxSpeed(FILTERWHEEL_DEFAULT_SPEED),
      acceleration(FILTERWHEEL_DEFAULT_ACCEL)
{
    // Create TMC2209 driver with SoftwareSerial
    driver = new TMC2209Stepper(&TMCSerial, 0.11f, FILTERWHEEL_DRIVER_ADDRESS);
    
    // Create AccelStepper in DRIVER mode (step/dir pins)
    stepper = new AccelStepper(AccelStepper::DRIVER, FILTERWHEEL_STEP_PIN, FILTERWHEEL_DIR_PIN);
}

void FilterWheel::begin() {
    // Initialize pins
    pinMode(FILTERWHEEL_EN_PIN, OUTPUT);
    pinMode(FILTERWHEEL_STEP_PIN, OUTPUT);
    pinMode(FILTERWHEEL_DIR_PIN, OUTPUT);
    pinMode(FILTERWHEEL_DIAG_PIN, INPUT);
    
    // Start TMC serial communication
    TMCSerial.begin(115200);
    
    // Initialize TMC2209 driver
    driver->begin();
    driver->toff(5);                                    // Enable driver
    driver->rms_current(FILTERWHEEL_MOTOR_CURRENT);     // Set motor current in mA
    driver->microsteps(FILTERWHEEL_MICROSTEPS);         // Set microstepping
    driver->pwm_autoscale(true);                        // Enable automatic current scaling
    driver->en_spreadCycle(false);                      // Use StealthChop (silent mode)
    
    // Enable the driver
    digitalWrite(FILTERWHEEL_EN_PIN, LOW);
    
    // Configure AccelStepper
    stepper->setMaxSpeed(maxSpeed);
    stepper->setAcceleration(acceleration);
    
    // Load position from EEPROM
    loadPositionFromEEPROM();
    
    // Set stepper to the loaded slot position
    long stepPosition = slotToSteps(currentSlot);
    stepper->setCurrentPosition(stepPosition);
    
    wasMoving = false;
    
    delay(100); // Allow driver to initialize
}

void FilterWheel::moveToSlot(uint8_t slot) {
    // Clamp to valid slot range
    if (slot >= FILTERWHEEL_SLOTS) {
        slot = FILTERWHEEL_SLOTS - 1;
    }
    
    // Enable motor driver before moving
    digitalWrite(FILTERWHEEL_EN_PIN, LOW);
    
    // Calculate shortest path considering circular wrap-around
    int8_t currentPos = getCurrentSlot();
    int8_t forwardDistance = (slot - currentPos + FILTERWHEEL_SLOTS) % FILTERWHEEL_SLOTS;
    int8_t backwardDistance = (currentPos - slot + FILTERWHEEL_SLOTS) % FILTERWHEEL_SLOTS;
    
    long currentSteps = stepper->currentPosition();
    long targetSteps;
    
    // Choose shortest path
    if (forwardDistance <= backwardDistance) {
        // Move forward (positive direction)
        targetSteps = currentSteps + (forwardDistance * stepsPerSlot);
    } else {
        // Move backward (negative direction) - shorter to wrap around
        targetSteps = currentSteps - (backwardDistance * stepsPerSlot);
    }
    
    stepper->moveTo(targetSteps);
    
    // Update current slot (will be at this slot when movement completes)
    currentSlot = slot;
}

void FilterWheel::halt() {
    // Emergency stop - halt immediately and disable motor
    stepper->stop();
    stepper->setCurrentPosition(stepper->currentPosition()); // Update target to current position
    digitalWrite(FILTERWHEEL_EN_PIN, HIGH); // Disable motor driver
    wasMoving = false;
    // Update currentSlot based on actual position
    currentSlot = stepsToSlot(stepper->currentPosition());
}

void FilterWheel::update() {
    // Execute one step if needed (must be called repeatedly in loop)
    stepper->run();
    
    // Detect motion completion for EEPROM save
    bool isCurrentlyMoving = stepper->isRunning();
    
    // Save position and power down motor when motion stops (was moving, now stopped)
    if (wasMoving && !isCurrentlyMoving) {
        savePositionToEEPROM();
        // Disable motor driver to reduce power consumption and heat
        digitalWrite(FILTERWHEEL_EN_PIN, HIGH);
    }
    
    wasMoving = isCurrentlyMoving;
}

uint8_t FilterWheel::getCurrentSlot() {
    return currentSlot;
}

bool FilterWheel::isMoving() {
    return stepper->isRunning();
}

void FilterWheel::setCurrentSlot(uint8_t slot) {
    // Set current position without moving (calibration)
    if (slot >= FILTERWHEEL_SLOTS) {
        slot = FILTERWHEEL_SLOTS - 1;
    }
    
    currentSlot = slot;
    long stepPosition = slotToSteps(slot);
    stepper->setCurrentPosition(stepPosition);
    
    // Save calibrated position immediately
    savePositionToEEPROM();
}

void FilterWheel::setMaxSpeed(float speed) {
    maxSpeed = speed;
    stepper->setMaxSpeed(speed);
}

void FilterWheel::setAcceleration(float accel) {
    acceleration = accel;
    stepper->setAcceleration(accel);
}

float FilterWheel::getMaxSpeed() {
    return maxSpeed;
}

void FilterWheel::setStepsPerSlot(long steps) {
    if (steps > 0 && steps < 65536) {  // Reasonable range
        stepsPerSlot = steps;
        savePositionToEEPROM();  // Save immediately
    }
}

long FilterWheel::getStepsPerSlot() {
    return stepsPerSlot;
}

void FilterWheel::savePositionToEEPROM() {
    // Save slot number and stepsPerSlot with checksum validation
    // Format: [slot:1byte][stepsHigh:1byte][stepsLow:1byte][checksum:2bytes]
    uint8_t stepsHigh = (stepsPerSlot >> 8) & 0xFF;
    uint8_t stepsLow = stepsPerSlot & 0xFF;
    uint16_t checksum = calculateChecksum16(currentSlot, stepsPerSlot);
    uint8_t checksumHigh = (checksum >> 8) & 0xFF;
    uint8_t checksumLow = checksum & 0xFF;
    
    EEPROM.write(FILTERWHEEL_EEPROM_ADDR, currentSlot);
    EEPROM.write(FILTERWHEEL_EEPROM_ADDR + 1, stepsHigh);
    EEPROM.write(FILTERWHEEL_EEPROM_ADDR + 2, stepsLow);
    EEPROM.write(FILTERWHEEL_EEPROM_ADDR + 3, checksumHigh);
    EEPROM.write(FILTERWHEEL_EEPROM_ADDR + 4, checksumLow);
}

void FilterWheel::loadPositionFromEEPROM() {
    // Load slot number and stepsPerSlot with checksum validation
    uint8_t storedSlot = EEPROM.read(FILTERWHEEL_EEPROM_ADDR);
    uint8_t stepsHigh = EEPROM.read(FILTERWHEEL_EEPROM_ADDR + 1);
    uint8_t stepsLow = EEPROM.read(FILTERWHEEL_EEPROM_ADDR + 2);
    uint8_t checksumHigh = EEPROM.read(FILTERWHEEL_EEPROM_ADDR + 3);
    uint8_t checksumLow = EEPROM.read(FILTERWHEEL_EEPROM_ADDR + 4);
    
    long storedSteps = ((long)stepsHigh << 8) | stepsLow;
    uint16_t storedChecksum = ((uint16_t)checksumHigh << 8) | checksumLow;
    
    // Verify checksum
    uint16_t calculatedChecksum = calculateChecksum16(storedSlot, storedSteps);
    
    // Validate slot range, steps range, and checksum
    if (storedSlot < FILTERWHEEL_SLOTS && storedSteps > 0 && storedSteps < 65536 && storedChecksum == calculatedChecksum) {
        currentSlot = storedSlot;
        stepsPerSlot = storedSteps;
    } else {
        // Invalid data, use defaults
        currentSlot = 0;
        stepsPerSlot = FILTERWHEEL_STEPS_PER_SLOT;
        // Save valid defaults immediately
        savePositionToEEPROM();
    }
}

uint8_t FilterWheel::getSlotCount() {
    return FILTERWHEEL_SLOTS;
}

uint32_t FilterWheel::getDiagnostics() {
    // Read TMC2209 GSTAT register to check driver status
    // Returns 0 if driver is not responding
    return driver->GSTAT();
}

long FilterWheel::slotToSteps(uint8_t slot) {
    // Convert slot number to absolute step position
    return (long)slot * stepsPerSlot;
}

uint8_t FilterWheel::stepsToSlot(long steps) {
    // Convert step position to slot number
    long slot = steps / stepsPerSlot;
    
    // Clamp to valid range
    if (slot < 0) slot = 0;
    if (slot >= FILTERWHEEL_SLOTS) slot = FILTERWHEEL_SLOTS - 1;
    
    return (uint8_t)slot;
}

uint16_t FilterWheel::calculateChecksum16(uint8_t slot, long steps) {
    // 16-bit checksum for slot and stepsPerSlot
    uint16_t checksum = slot;
    checksum ^= (steps & 0xFF);
    checksum ^= ((steps >> 8) & 0xFF);
    checksum = (checksum << 8) | (checksum ^ 0xFF);
    return checksum;
}
