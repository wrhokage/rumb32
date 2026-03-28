#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <math.h>
#include "pins_RUMBA32_CUSTOM.h"
#include "motor_ctrl.h"

// --- Configuration Constants ---
const float STROKE_MS         = 1800.0; 
const uint32_t FEED_ADVANCE_MS = 800;   
const int THICK_MS_PER_TENTH  = 120;    
const int DEFAULT_BATCH_SIZE  = 10;     
const int DEFAULT_THICKNESS   = 15;     // 1.5mm

// --- Objects ---
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// --- System State ---
bool is_slicing = false;
int r_thick = DEFAULT_THICKNESS;
float r_car = 0.6f; 
int slices_completed = 0;
int total_target_slices = 0;
uint32_t state_timer = 0;

enum SlicerState {
    STATE_IDLE,
    STATE_START_RECIPE,
    STATE_SPIN_UP_BLADE,
    STATE_HOMING_BEFORE_START,
    STATE_FEED_THICKNESS,
    STATE_CUTTING_STROKE,
    STATE_RETURN_STROKE,
    STATE_ADVANCE_FEED,
    STATE_RECIPE_COMPLETE
} current_state = STATE_IDLE;

// --- Function Prototypes ---
void processSlicingTask();
void checkStandaloneTrigger();
void checkEsp32Trigger();
void haltSystem();
void updateEsp32UI(const char* mode);

void setup() {
    Serial.begin(115200);      
    Serial1.begin(115200); // UART to ESP32-P4
    
    Wire.begin(); 
    pwm.begin();
    pwm.setPWMFreq(1600);

    initMotors(); 

    pinMode(PIN_SAFETY_LOOP, INPUT_PULLUP);
    pinMode(PIN_START, INPUT_PULLUP);       
    pinMode(PIN_HOME_SENSOR, INPUT_PULLUP); 
    
    haltSystem();
    Serial.println("System Ready.");
}

void loop() {
    if (digitalRead(PIN_SAFETY_LOOP) == HIGH) { 
        if (is_slicing) haltSystem();
        return; 
    }
    checkStandaloneTrigger();
    checkEsp32Trigger();
    processSlicingTask();
}

// --- Triggers ---

void checkEsp32Trigger() {
    if (Serial1.available() > 0) {
        String cmd = Serial1.readStringUntil('\n');
        if (cmd.indexOf("START") >= 0 && !is_slicing) {
            total_target_slices = DEFAULT_BATCH_SIZE;
            slices_completed = 0;
            updateEsp32UI("BATCH_10");
            is_slicing = true;
            state_timer = millis();
            current_state = STATE_START_RECIPE;
        } else if (cmd.indexOf("STOP") >= 0) {
            haltSystem();
        }
    }
}

void checkStandaloneTrigger() {
    if (is_slicing) return;

    if (digitalRead(PIN_START) == LOW) {
        uint32_t pressStartTime = millis();
        bool isContinuous = false;

        while (digitalRead(PIN_START) == LOW) {
            if (millis() - pressStartTime > 6000 && !isContinuous) {
                isContinuous = true;
                total_target_slices = 9999; 
                updateEsp32UI("CONTINUOUS");
            }
            delay(10);
        }

        if (!isContinuous && millis() - pressStartTime > 50) { 
            total_target_slices = 10;
            updateEsp32UI("BATCH_10");
        } else if (!isContinuous) return;

        slices_completed = 0;
        is_slicing = true;
        state_timer = millis();
        current_state = STATE_START_RECIPE;
    }
}

// --- Slicing State Machine ---

void processSlicingTask() {
    if (!is_slicing) return;
    uint32_t elapsed = millis() - state_timer;

    switch (current_state) {
        case STATE_START_RECIPE:
            digitalWrite(PIN_BLADE, HIGH); 
            state_timer = millis();
            current_state = STATE_SPIN_UP_BLADE;
            break;

        case STATE_SPIN_UP_BLADE:
            if (elapsed > 2000) { 
                state_timer = millis();
                current_state = STATE_HOMING_BEFORE_START;
            }
            break;

        case STATE_HOMING_BEFORE_START:
            setMotor(MOTOR_CARRIAGE, 0.4f, DIR_REVERSE);
            if (digitalRead(PIN_HOME_SENSOR) == LOW) {
                stopMotor(MOTOR_CARRIAGE);
                state_timer = millis();
                current_state = STATE_FEED_THICKNESS;
            }
            break;

        case STATE_FEED_THICKNESS:
            setMotor(MOTOR_THICKNESS, 0.5f, DIR_FORWARD);
            if (elapsed > (r_thick * THICK_MS_PER_TENTH)) { 
                stopMotor(MOTOR_THICKNESS);
                state_timer = millis();
                current_state = STATE_CUTTING_STROKE;
            }
            break;

        case STATE_CUTTING_STROKE:
            if (elapsed < STROKE_MS) {
                float multiplier = sin(M_PI * (float)elapsed / STROKE_MS);
                setMotor(MOTOR_CARRIAGE, multiplier * r_car, DIR_FORWARD);
            } else {
                stopMotor(MOTOR_CARRIAGE);
                state_timer = millis();
                current_state = STATE_RETURN_STROKE;
            }
            break;

        case STATE_RETURN_STROKE:
            setMotor(MOTOR_CARRIAGE, r_car, DIR_REVERSE);
            if (digitalRead(PIN_HOME_SENSOR) == LOW) {
                stopMotor(MOTOR_CARRIAGE);
                state_timer = millis();
                current_state = STATE_ADVANCE_FEED; 
            }
            break;

        case STATE_ADVANCE_FEED:
            setMotor(MOTOR_FEED, 0.39f, DIR_FORWARD); 
            if (elapsed > FEED_ADVANCE_MS) {
                stopMotor(MOTOR_FEED);
                slices_completed++;
                
                // CRITICAL: Send both current val and target for the Progress Bar
                Serial1.print("{\"cmd\":\"SLICE_COUNT\",\"val\":");
                Serial1.print(slices_completed);
                Serial1.print(",\"target\":");
                Serial1.print(total_target_slices);
                Serial1.println("}");

                if (slices_completed < total_target_slices) {
                    state_timer = millis();
                    current_state = STATE_FEED_THICKNESS; 
                } else {
                    current_state = STATE_RECIPE_COMPLETE;
                }
            }
            break;

        case STATE_RECIPE_COMPLETE:
            haltSystem();
            break;

        default: break;
    }
}

void updateEsp32UI(const char* mode) {
    Serial1.print("{\"cmd\":\"MODE_UPDATE\",\"mode\":\"");
    Serial1.print(mode);
    Serial1.print("\",\"target\":");
    Serial1.print(total_target_slices);
    Serial1.println("}");
}

void haltSystem() {
    is_slicing = false;
    current_state = STATE_IDLE;
    stopAllMotors();
    updateEsp32UI("IDLE");
}