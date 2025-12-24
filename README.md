# Solder Fume Extractor Control Program

## Overview

This project is a firmware application for the **Teensy LC microcontroller** that controls a solder fume extractor with the following peripherals:
- **Rotary Encoder** with integrated button
- **Momentary Push Button**
- **PWM Output** for fan speed control (0-100% duty cycle)
- **Digital Output** for ON/OFF control

The program provides intuitive control with debouncing and serial feedback for monitoring.

---

## Hardware Configuration

### Pin Assignments

| Peripheral | Pin | Purpose |
|---|---|---|
| Rotary Encoder CLK | GPIO 21 | Encoder clock signal (interrupt) |
| Rotary Encoder DT | GPIO 22 | Encoder data signal |
| Rotary Encoder Button | GPIO 23 | Encoder integrated button (INPUT_PULLUP) |
| Momentary Switch | GPIO 20 | Momentary button (INPUT_PULLUP) |
| PWM Output | GPIO 17 | PWM signal for fan speed control (0-255) |
| Digital Output | GPIO 18 | Digital ON/OFF control |

### Requirements

- **Microcontroller**: Teensy LC
- **Encoder Library**: Paul Stoffregen's Encoder library (included via platformio.ini)
- **Board Support**: Teensy platform via PlatformIO
- **Development Tool**: PlatformIO

---

## Functionality

### 1. Rotary Encoder (PWM Control)

**CLK Pin 21, DT Pin 22, Button Pin 23**

- The encoder controls the PWM duty cycle for fan speed
- **Counter-clockwise rotation**: Increases duty cycle by 5% per detent
- **Clockwise rotation**: Decreases duty cycle by 5% per detent
- **Encoder Button (Press)**: Toggles PWM between two states:
  - **OFF** → 0% duty cycle (fan stops)
  - **ON** → 50% duty cycle (fan at half speed)
- **Constraints**: Duty cycle is automatically bounded to 0-100%

**Example Usage:**
1. Press encoder button → PWM enabled at 50%
2. Rotate CCW → PWM increases to 55%, 60%, 65%... up to 100%
3. Rotate CW → PWM decreases back down
4. Press button again → PWM disabled to 0%

### 2. Momentary Switch (Digital Output)

**Pin 20**

- Toggles the digital output on GPIO 18 between HIGH and LOW
- Each button press switches the state:
  - **First press** → Digital output goes HIGH (ON)
  - **Second press** → Digital output goes LOW (OFF)
  - Pattern repeats...

### 3. PWM Output

**Pin 17**

- Generates a PWM signal at **10 kHz frequency**
- Suitable for driving DC fans or similar devices
- Duty cycle range: **0-255** (8-bit PWM)
- **Percentage mapping**: (duty_cycle / 255) × 100 = percentage

### 4. Digital Output

**Pin 18**

- Simple HIGH/LOW digital output
- Controlled by the momentary switch
- Can drive relays, LEDs, or other digital loads

---

## Program Structure

### Main Components

```
src/main.cpp
├── PIN DEFINITIONS (Lines 3-12)
│   └── Define all GPIO pin assignments
│
├── CONFIGURATION (Lines 14-18)
│   └── Adjustable parameters (debounce timing, PWM step size)
│
├── GLOBAL VARIABLES (Lines 20-35)
│   ├── Encoder object instance
│   ├── Output state variables
│   └── Debouncing timers
│
├── SETUP & INITIALIZATION (Lines 49-80)
│   ├── setup() - Main initialization
│   ├── setup_pins() - Configure all GPIO pins
│   └── setup_pwm() - Configure PWM frequency
│
├── MAIN LOOP (Lines 82-110)
│   ├── Poll encoder position
│   ├── Update PWM based on rotation
│   ├── Check encoder button
│   └── Check momentary switch
│
└── INPUT/OUTPUT FUNCTIONS (Lines 112-195)
    ├── read_encoder_button() - Handle encoder button presses
    ├── read_momentary_switch() - Handle switch presses
    ├── update_pwm_output() - Apply PWM duty cycle
    ├── update_digital_output() - Set digital output state
    └── print_status() - Display status via serial
```

### Key Functions

#### `setup()`
Initializes serial communication (115200 baud), configures pins, and sets up PWM.

#### `loop()`
Main execution loop that:
1. Polls encoder position every 10ms
2. Detects rotation and updates PWM accordingly
3. Reads encoder button input
4. Reads momentary switch input

#### `read_encoder_button()`
- Monitors GPIO 23 for button press
- Implements 50ms debouncing
- Toggles PWM between 0% and 50%
- Waits for button release before accepting new input

#### `read_momentary_switch()`
- Monitors GPIO 20 for button press
- Implements 50ms debouncing
- Toggles digital output state
- Waits for button release before accepting new input

#### `update_pwm_output()`
Converts duty cycle percentage (0-100) to PWM value:
```
pwm_value = (duty_cycle * 255) / 100
analogWrite(PIN_17, pwm_value)
```

#### `print_status()`
Displays current state:
```
Status: PWM=50% | Digital_Out=ON
```

#### `send_heartbeat()`
Sends a heartbeat message every 5 seconds over serial and blinks the onboard LED:
- Displays system runtime in seconds
- Confirms system is running and responsive
- Blinks the onboard LED (Pin 13) for 100ms as visual confirmation
- Non-blocking operation for serial output (LED blink uses a blocking 100ms delay)

**Example Serial Output:**
```
[HEARTBEAT] Running for 5 seconds - System OK
[HEARTBEAT] Running for 10 seconds - System OK
[HEARTBEAT] Running for 15 seconds - System OK
```

**Visual Indication:**
- Every 5 seconds, the onboard LED blinks briefly (100ms pulse)
- Confirms the system is operational without requiring a serial connection

---

## Configuration Options

Edit these defines in `src/main.cpp` to customize behavior:

```cpp
#define PWM_STEP_PERCENT    5        // Duty cycle change per encoder detent
#define ENCODER_DEBOUNCE_MS 50       // Button debounce time (milliseconds)
#define ENCODER_POLL_MS     10       // Encoder polling interval (milliseconds)
```

---

## Serial Communication

The program outputs diagnostic information via serial at **115200 baud**.

### Startup Output
```
========================================
Teensy LC Solder Fume Extractor Control
========================================

Pins configured:
  Encoder CLK:        Pin 21
  Encoder DT:         Pin 22
  Encoder Button:     Pin 23
  Momentary Switch:   Pin 20
  PWM Output:         Pin 17
  Digital Output:     Pin 18

PWM configured:
  Frequency:   10 kHz
  Initial:     0% (OFF)

Initialization complete!
Ready to accept commands.
```

### Runtime Output Examples
```
[Encoder Button] Pressed -> PWM enabled (50%)
Status: PWM=50% | Digital_Out=OFF

[Momentary Switch] Pressed -> Digital output ON
Status: PWM=50% | Digital_Out=ON

Status: PWM=55% | Digital_Out=ON
Status: PWM=60% | Digital_Out=ON
```

---

## Building & Uploading

### Prerequisites
1. Install PlatformIO
2. Connect Teensy LC via USB
3. Install Teensy loader software (if needed)

### Build the Project
```bash
# Using platformio CLI
python -m platformio run --environment teensylc

# Or from within VS Code PlatformIO extension
# Click "Build" button
```

### Upload to Teensy
```bash
# With auto-upload
python -m platformio run --environment teensylc --target upload

# Or press "Upload" button in VS Code
```

### View Serial Output
Use VS Code's built-in serial monitor or any serial terminal:
```bash
python -m platformio device monitor --environment teensylc --baud 115200
```

---

## Memory Usage

```
RAM:   [===       ]  25.7% (used 2104 bytes from 8192 bytes)
Flash: [===       ]  26.4% (used 16788 bytes from 63488 bytes)
```

Plenty of memory available for future enhancements!

---

## Library Dependencies

### Encoder Library
- **Name**: Paul Stoffregen's Encoder
- **Version**: 1.4.4
- **Purpose**: Optimized rotary encoder handling for Teensy boards
- **Repository**: https://github.com/PaulStoffregen/Encoder

The library handles all the timing-critical interrupt-driven encoder reading automatically.

---

## Troubleshooting

### Encoder not responding
- Check physical connections to pins 21, 22, 23
- Verify encoder library is installed: `pinMode Encoder` in serial output
- Try rotating slowly to ensure proper detection

### PWM output not working
- Verify GPIO 17 is connected to load (fan, driver circuit, etc.)
- Check that PWM is enabled (press encoder button)
- Use oscilloscope to verify signal on pin 17

### Momentary switch not responding
- Check GPIO 20 connection to ground
- Verify button press is creating a logical LOW signal
- Try adjusting `ENCODER_DEBOUNCE_MS` if experiencing chatter

### Serial output not visible
- Check baud rate is set to 115200
- Verify USB cable is properly connected
- Try unplugging and replugging Teensy LC

---

## Future Enhancements

Possible improvements to the firmware:

1. **EEPROM Storage**: Save last PWM setting and restore on boot
2. **LCD Display**: Show real-time PWM percentage and output states
3. **Pot Input**: Add analog input for alternative speed control
4. **Temperature Sensor**: Monitor and auto-adjust fan speed based on temperature
5. **Runtime Statistics**: Track total runtime and operating hours
6. **Multiple Profiles**: Store and recall different operational presets

---

## License & Notes

This is a custom firmware for the Solder Fume Extractor project. Feel free to modify and extend as needed.

**Author**: Created for Teensy LC platform using PlatformIO
**Date**: 2025
**Board**: Teensy LC (MKL26Z64)

---

## Quick Start Checklist

- [ ] Install PlatformIO
- [ ] Connect Teensy LC via USB
- [ ] Run `python -m platformio run --environment teensylc` to build
- [ ] Upload to Teensy
- [ ] Open serial monitor at 115200 baud
- [ ] Test encoder rotation (CW/CCW)
- [ ] Test encoder button (toggle PWM)
- [ ] Test momentary switch (toggle digital output)
- [ ] Verify PWM signal on GPIO 17
- [ ] Verify digital output signal on GPIO 18
