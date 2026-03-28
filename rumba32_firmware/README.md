# RUMBA32 Industrial Slicer Firmware

**Project Description:**
This project provides robust, automated motion-control and safety firmware for an industrial slicer system, built on the RUMBA32 MCU using the PlatformIO environment. It orchestrates six high-current motor subsystems via BTS7960 H-bridges and a PCA9685 PWM expander, ensuring precise, deterministic control while offloading timing from the main processor. At its core is a strict, fail-safe architecture featuring hardwired emergency loops, opto-isolated blade contactor monitoring, and real-time software interlocks. Acting as a modular automation controller, the system utilizes a JSON-over-UART protocol to execute complex, multi-step slicing "recipes" while continuously broadcasting system status and enforcing heartbeat supervision to guarantee operator safety.

---

## Repository Layout
- `platformio.ini` — PlatformIO environment and dependencies
- `include/config.h` — Master pin and channel configuration
- `include/motor_ctrl.h` — Motor definitions and directions
- `src/main.cpp` — Main initialization and safety loop
- `src/motor_ctrl.cpp` — BTS7960 & PCA9685 motor control logic
- `.gitignore` — Excludes build artifacts

## Quick Start (Build and Flash)
Since we are bypassing the VS Code ConPTY terminal bug, use a standard Windows Command Prompt for all CLI commands.

1. Open your external **Command Prompt** and navigate to the project folder.
2. **Build the firmware:**
   ```bash
   pio run