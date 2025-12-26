#pragma once

#include <Arduino.h>
#include "FilterWheel.hpp"

class FilterWheelProtocol {
public:
    FilterWheelProtocol(FilterWheel* wheel);
    
    // Process incoming serial data
    void processCommand();
    
private:
    FilterWheel* filterWheel;
    String commandBuffer;
    
    // Helper functions
    void sendResponse(const String& response);
    String toHex(long value, int digits);
    long fromHex(const String& hexStr);
    
    // Command handlers
    void handleGetPosition();           // :WGP#
    void handleGetSlotCount();          // :WGS#
    void handleMoveToSlot();            // :WM#
    void handleGetIsMoving();           // :WI#
    void handleHalt();                  // :WQ#
    void handleSetHome();               // :WH#
    void handleSetSpeed();              // :WF####
    void handleGetSpeed();              // :WGF#
    void handleSetAcceleration();       // :WA####
    void handleGetVersion();            // :WV#
    void handleGetDiagnostics();        // :WD#
    void handleGetStepsPerSlot();       // :WGT#
    void handleSetStepsPerSlot();       // :WST####
};
