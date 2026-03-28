#include "motor_ctrl.h"
#include "pins_RUMBA32_CUSTOM.h"
#include <Arduino.h>

// External PWM object from main.cpp
extern Adafruit_PWMServoDriver pwm;

void initMotors() {
    // 1. Initialize all BTS7960 Enable pins as outputs
    pinMode(PIN_EN_CARRIAGE_R, OUTPUT); pinMode(PIN_EN_CARRIAGE_L, OUTPUT);
    pinMode(PIN_EN_FEED_R, OUTPUT);     pinMode(PIN_EN_FEED_L, OUTPUT);
    pinMode(PIN_EN_THICK_R, OUTPUT);    pinMode(PIN_EN_THICK_L, OUTPUT);
    pinMode(PIN_EN_CONV_R, OUTPUT);     pinMode(PIN_EN_CONV_L, OUTPUT);
    pinMode(PIN_EN_DEFLECT_R, OUTPUT);  pinMode(PIN_EN_DEFLECT_L, OUTPUT);
    pinMode(PIN_EN_CHAIN_R, OUTPUT);    pinMode(PIN_EN_CHAIN_L, OUTPUT);

    // 2. Initialize Blade Relay pin (PA1 Heater Port)
    pinMode(PIN_BLADE, OUTPUT);
    digitalWrite(PIN_BLADE, LOW); // Start with Blade OFF

    // 3. Ensure all enables start LOW (Disabled for safety)
    stopAllMotors();
}

void setMotor(rumba_motor_t motor, float speed, rumba_dir_t dir) {
    // Convert 0.0-1.0 float to 12-bit PWM (0-4095)
    uint16_t duty = (uint16_t)(speed * 4095.0f);
    
    uint8_t ch_fwd = 255, ch_rev = 255;
    int en_r = -1, en_l = -1;
    
    switch (motor) {
        case MOTOR_CARRIAGE:  
            ch_fwd = CH_CARRIAGE_FWD; ch_rev = CH_CARRIAGE_REV; 
            en_r = PIN_EN_CARRIAGE_R; en_l = PIN_EN_CARRIAGE_L;
            break;
        case MOTOR_FEED:      
            ch_fwd = CH_FEED_FWD;     ch_rev = CH_FEED_REV;     
            en_r = PIN_EN_FEED_R;     en_l = PIN_EN_FEED_L;
            break;
        case MOTOR_THICKNESS: 
            ch_fwd = CH_THICK_FWD;    ch_rev = CH_THICK_REV;    
            en_r = PIN_EN_THICK_R;    en_l = PIN_EN_THICK_L;
            break;
        case MOTOR_CONVEYOR:  
            ch_fwd = CH_CONV_FWD;     ch_rev = CH_CONV_REV;     
            en_r = PIN_EN_CONV_R;     en_l = PIN_EN_CONV_L;
            break;
        case MOTOR_DEFLECT:   
            ch_fwd = CH_DEFLECT_FWD;  ch_rev = CH_DEFLECT_REV;  
            en_r = PIN_EN_DEFLECT_R;  en_l = PIN_EN_DEFLECT_L;
            break;
        case MOTOR_CHAIN:     
            ch_fwd = CH_CHAIN_FWD;    ch_rev = CH_CHAIN_REV;    
            en_r = PIN_EN_CHAIN_R;    en_l = PIN_EN_CHAIN_L;
            break;
        default: return;
    }

    if (dir == DIR_FORWARD) {
        // Enable the BTS7960 logic
        digitalWrite(en_r, HIGH); digitalWrite(en_l, HIGH);
        pwm.setPWM(ch_fwd, 0, duty);
        pwm.setPWM(ch_rev, 0, 4096); // Fully Off
    } 
    else if (dir == DIR_REVERSE) {
        digitalWrite(en_r, HIGH); digitalWrite(en_l, HIGH);
        pwm.setPWM(ch_fwd, 0, 4096);
        pwm.setPWM(ch_rev, 0, duty);
    } 
    else { // DIR_STOP
        pwm.setPWM(ch_fwd, 0, 4096);
        pwm.setPWM(ch_rev, 0, 4096);
        // Disable the BTS7960 logic to save power/prevent hum
        digitalWrite(en_r, LOW); digitalWrite(en_l, LOW);
    }
}

void stopMotor(rumba_motor_t motor) {
    setMotor(motor, 0.0f, DIR_STOP);
}

void stopAllMotors() {
    stopMotor(MOTOR_CARRIAGE);
    stopMotor(MOTOR_FEED);
    stopMotor(MOTOR_THICKNESS);
    stopMotor(MOTOR_CONVEYOR);
    stopMotor(MOTOR_DEFLECT);
    stopMotor(MOTOR_CHAIN);
    
    // Hard kill for the blade relay
    digitalWrite(PIN_BLADE, LOW); 
}