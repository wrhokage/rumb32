#include "uart_comm.h"
#include "cutting_logic.h" 
#include "motor_ctrl.h"    
#include "config.h"
#include <ArduinoJson.h>

extern int r_thick;
extern float r_conv;
extern float r_car;
extern float r_chain;
extern int r_feed_target;
extern int current_feed_mm;
extern bool is_slicing;

String inputBuffer = "";

void initUART() {
    SERIAL_UI.begin(UI_BAUD);
    delay(100);
    sendEvent("BOOT", "RUMBA32 Core Online");
}

void update_esp32_slider() {
    JsonDocument doc; 
    doc["cmd"] = "UPDATE_FEED";
    doc["val"] = current_feed_mm;
    serializeJson(doc, SERIAL_UI);
    SERIAL_UI.println();
}

void processUARTCommands() {
    while (SERIAL_UI.available() > 0) {
        char c = SERIAL_UI.read();
        if (c == '\n') {
            inputBuffer.trim(); 
            if (inputBuffer.length() > 0) {
                JsonDocument doc; 
                DeserializationError error = deserializeJson(doc, inputBuffer);

                if (!error) {
                    const char* cmd = doc["cmd"] | "";

                    // 1. START RECIPE
                    if (strcmp(cmd, "start_recipe") == 0) {
                        int slices = doc["slices"] | 1;
                        r_thick = doc["thick"] | 15;
                        r_conv = doc["conv"] | 0.35;
                        r_car = doc["car"] | 0.50;
                        r_chain = doc["chain"] | 0.50;
                        r_feed_target = doc["feed"] | 0;

                        // SAFETY FIX: Must be LOW to indicate a closed/safe circuit
                        bool estop_safe = (digitalRead(PIN_ESTOP) == LOW);
                        bool safety_safe = (digitalRead(PIN_SAFETY_LOOP) == LOW);

                        if (estop_safe && safety_safe) {
                            sendEvent("LOG", "Recipe Started");
                            startRecipe(slices); 
                        } else {
                            // Tell the ESP32 exactly what is wrong
                            if (!estop_safe) sendEvent("ERROR", "E-Stop Active");
                            if (!safety_safe) sendEvent("ERROR", "Safety Guard Open");
                        }
                    }

                    // 2. STOP MACHINE
                    else if (strcmp(cmd, "stop") == 0 || strcmp(cmd, "EMERGENCY_STOP") == 0) {
                        is_slicing = false;
                        stopAllMotors(); 
                        digitalWrite(PIN_BLADE, LOW); // Force relay off
                        initCuttingLogic();           // Reset FSM states
                        sendEvent("LOG", "HALTED");
                    }

                    // 3. CALIBRATE / HOME
                    else if (strcmp(cmd, "CALIBRATE") == 0) {
                        if (!is_slicing) {
                            sendEvent("LOG", "Homing Started");
                            homeThicknessMotor(); 
                        }
                    }

                    // 4. SHARPEN / CLEANING
                    else if (strcmp(cmd, "SHARPEN") == 0) {
                        bool active = doc["active"] | false;
                        setSharpenMode(active);
                        sendEvent("LOG", active ? "Sharpening ON" : "Sharpening OFF");
                    }
                    else if (strcmp(cmd, "CLEANING_MODE") == 0) {
                        is_slicing = false;
                        runCleaningMode();
                        sendEvent("LOG", "Cleaning Mode Active");
                    }
                }
            }
            inputBuffer = ""; 
        } else {
            inputBuffer += c;
        }
    }
}

void sendEvent(const char* event_type, const char* msg) {
    JsonDocument doc;
    doc["evt"] = event_type;
    if (msg != nullptr) doc["msg"] = msg;
    serializeJson(doc, SERIAL_UI);
    SERIAL_UI.println();
}