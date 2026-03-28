#ifndef MOTOR_CTRL_H
#define MOTOR_CTRL_H

#include <Adafruit_PWMServoDriver.h>

// --- Motor Enums ---
typedef enum {
    MOTOR_CARRIAGE, 
    MOTOR_FEED, 
    MOTOR_THICKNESS,
    MOTOR_CONVEYOR, 
    MOTOR_DEFLECT, 
    MOTOR_CHAIN
} rumba_motor_t;

// --- Direction Enums ---
typedef enum {
    DIR_STOP, 
    DIR_FORWARD, 
    DIR_REVERSE
} rumba_dir_t;

// --- Core Motor Control ---
/**
 * @brief Initializes BTS7960 enable pins and sets initial safety state.
 */
void initMotors(); 

/**
 * @brief Sets speed and direction for a specific motor.
 * @param speed Float from 0.0 to 1.0
 */
void setMotor(rumba_motor_t motor, float speed, rumba_dir_t dir);

/**
 * @brief Immediately stops a specific motor and disables its driver.
 */
void stopMotor(rumba_motor_t motor);

/**
 * @brief Emergency stop for all motors and the blade relay.
 */
void stopAllMotors();

// --- Advanced Machine Modes ---
/**
 * @brief Homing sequence for the thickness/slicing gauge.
 */
void homeThicknessMotor();

/**
 * @brief Specialized movement for cleaning the blade and tray.
 */
void runCleaningMode();

/**
 * @brief Toggles the sharpening stone engagement or speed.
 */
void setSharpenMode(bool active);

#endif // MOTOR_CTRL_H