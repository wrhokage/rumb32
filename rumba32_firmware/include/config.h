#ifndef CONFIG_H
#define CONFIG_H

#include "pins_RUMBA32_CUSTOM.h"

// --- System Communication (Sync to ESP32-P4) ---
// Serial1 maps to PA9 (TX) and PA10 (RX) on RUMBA32
#define SERIAL_UI          Serial1
#define UI_BAUD            115200

// --- PCA9685 PWM Expander Settings ---
#define PCA9685_ADDR       0x40
// 1600Hz prevents audible coil whine in BTS7960 drivers.
#define PCA9685_FREQ       1600   

// --- PCA9685 Channel Mapping ---
// Logic: Channels 0-6 and 10 are BTS7960 PWM outputs.
// Solenoid logic is mapped to channels 8 and 9.
#define CH_CARRIAGE_FWD    0      // Forward Stroke (Cut)
#define CH_CARRIAGE_REV    1      // Return Stroke (Home)
#define CH_FEED_FWD        2      // Meat Feed Advance (Toward Blade)
#define CH_FEED_REV        3      // Meat Feed Retract (Loading)
#define CH_THICK_FWD       4      // Thickness Indexing +
#define CH_THICK_REV       5      // Thickness Indexing -
#define CH_CONV_FWD        6      // Conveyor Belt Run/Speed
#define CH_CONV_REV        7      // Unused

// --- Solenoid "Catch & Drop" Logic ---
// FWD (Channel 8) = Extended (Home/Catch position)
// REV (Channel 9) = Retracted (Drop position)
#define CH_DEFLECT_FWD     8      
#define CH_DEFLECT_REV     9      

#define CH_CHAIN_FWD       10     // Catch Chain Speed
#define CH_CHAIN_REV       11     // Unused

// --- Timing & Calibration Constants ---
#define THICK_MS_PER_TENTH 120    // Calibration: ms move per 0.1mm
#define DROP_HOLD_MS       300    // Duration to stay retracted for a drop

#endif