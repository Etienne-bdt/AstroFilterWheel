#include "FilterWheelProtocol.hpp"

FilterWheelProtocol::FilterWheelProtocol(FilterWheel* wheel) 
    : filterWheel(wheel), commandBuffer("") {
}

void FilterWheelProtocol::processCommand() {
    while (Serial.available() > 0) {
        char c = Serial.read();
        
        // Commands start with ':' and end with '#'
        if (c == ':') {
            commandBuffer = "";
        } else if (c == '#') {
            // Process complete command
            // All filter wheel commands start with 'W'
            if (commandBuffer.startsWith("W")) {
                String cmd = commandBuffer.substring(1); // Remove 'W' prefix
                
                if (cmd == "GP") {
                    handleGetPosition();
                } else if (cmd == "GS") {
                    handleGetSlotCount();
                } else if (cmd.startsWith("M")) {
                    handleMoveToSlot();
                } else if (cmd == "I") {
                    handleGetIsMoving();
                } else if (cmd == "Q") {
                    handleHalt();
                } else if (cmd.startsWith("H")) {
                    handleSetHome();
                } else if (cmd == "GF") {
                    handleGetSpeed();
                } else if (cmd.startsWith("F")) {
                    handleSetSpeed();
                } else if (cmd.startsWith("A")) {
                    handleSetAcceleration();
                } else if (cmd == "V") {
                    handleGetVersion();
                } else if (cmd == "D") {
                    handleGetDiagnostics();
                } else if (cmd == "GT") {
                    handleGetStepsPerSlot();
                } else if (cmd.startsWith("ST")) {
                    handleSetStepsPerSlot();
                }
            }
            
            commandBuffer = "";
        } else {
            // Build command buffer
            commandBuffer += c;
        }
    }
}

void FilterWheelProtocol::sendResponse(const String& response) {
    Serial.print(response);
    Serial.print('#');
}

String FilterWheelProtocol::toHex(long value, int digits) {
    String hex = String(value, HEX);
    hex.toUpperCase();
    
    // Pad with leading zeros
    while (hex.length() < (unsigned int)digits) {
        hex = "0" + hex;
    }
    
    return hex;
}

long FilterWheelProtocol::fromHex(const String& hexStr) {
    return strtol(hexStr.c_str(), NULL, 16);
}

void FilterWheelProtocol::handleGetPosition() {
    // :WGP# - Get current slot position (single hex digit 0-4)
    uint8_t slot = filterWheel->getCurrentSlot();
    sendResponse(toHex(slot, 1));
}

void FilterWheelProtocol::handleGetSlotCount() {
    // :WGS# - Get slot count (2-digit hex, returns 05)
    uint8_t count = filterWheel->getSlotCount();
    sendResponse(toHex(count, 2));
}

void FilterWheelProtocol::handleMoveToSlot() {
    // :WM# - Move to slot (single hex digit 0-4)
    String hexValue = commandBuffer.substring(2); // Remove "WM"
    uint8_t slot = (uint8_t)fromHex(hexValue);
    filterWheel->moveToSlot(slot);
    // No response for this command
}

void FilterWheelProtocol::handleGetIsMoving() {
    // :WI# - Get is moving status (00 = stopped, 01 = moving)
    String status = filterWheel->isMoving() ? "01" : "00";
    sendResponse(status);
}

void FilterWheelProtocol::handleHalt() {
    // :WQ# - Emergency stop - halt immediately and disable motor
    filterWheel->halt();
    // No response for this command
}

void FilterWheelProtocol::handleSetHome() {
    // :WH# - Set current position as slot 0-4 (calibration)
    String hexValue = commandBuffer.substring(2); // Remove "WH"
    uint8_t slot = (uint8_t)fromHex(hexValue);
    filterWheel->setCurrentSlot(slot);
    // No response for this command
}

void FilterWheelProtocol::handleSetSpeed() {
    // :WF#### - Set speed in steps/sec (4-digit hex)
    String hexValue = commandBuffer.substring(2); // Remove "WF"
    long speed = fromHex(hexValue);
    if (speed > 0) {
        filterWheel->setMaxSpeed((float)speed);
    }
    // No response for this command
}

void FilterWheelProtocol::handleGetSpeed() {
    // :WGF# - Get current speed in steps/sec (4-digit hex)
    float currentSpeed = filterWheel->getMaxSpeed();
    sendResponse(toHex((long)currentSpeed, 4));
}

void FilterWheelProtocol::handleSetAcceleration() {
    // :WA#### - Set acceleration (4-digit hex)
    String hexValue = commandBuffer.substring(2); // Remove "WA"
    long accel = fromHex(hexValue);
    if (accel > 0) {
        filterWheel->setAcceleration((float)accel);
    }
    // No response for this command
}

void FilterWheelProtocol::handleGetVersion() {
    // :WV# - Get firmware version (2-digit hex)
    sendResponse("10");  // Version 1.0
}

void FilterWheelProtocol::handleGetDiagnostics() {
    // :WD# - Get TMC2209 GSTAT diagnostic register (8-digit hex)
    // Returns driver status, 0 = no communication, non-zero = driver responding
    uint32_t gstat = filterWheel->getDiagnostics();
    sendResponse(toHex(gstat, 8));
}

void FilterWheelProtocol::handleGetStepsPerSlot() {
    // :WGT# - Get steps per slot (4-digit hex)
    long steps = filterWheel->getStepsPerSlot();
    sendResponse(toHex(steps, 4));
}

void FilterWheelProtocol::handleSetStepsPerSlot() {
    // :WST#### - Set steps per slot (4-digit hex)
    String hexValue = commandBuffer.substring(3); // Remove "WST"
    long steps = fromHex(hexValue);
    if (steps > 0) {
        filterWheel->setStepsPerSlot(steps);
    }
    // No response for this command
}
