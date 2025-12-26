#include <Arduino.h>
#include "FilterWheel.hpp"
#include "FilterWheelProtocol.hpp"

// Create filter wheel and protocol handler instances
FilterWheel filterWheel;
FilterWheelProtocol protocol(&filterWheel);

void setup() {
  // Initialize serial communication at 9600 baud (standard for ASCOM)
  Serial.begin(9600);
  
  // Initialize filter wheel (TMC2209 + AccelStepper + EEPROM position restore)
  filterWheel.begin();
  
  // No startup message - ASCOM drivers don't expect unsolicited output
}

void loop() {
  // Update filter wheel stepper motor position (must be called continuously)
  filterWheel.update();
  
  // Process incoming filter wheel commands
  protocol.processCommand();
}