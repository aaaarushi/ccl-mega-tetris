# CCL Mega Tetris - Complete Setup Guide

This guide provides step-by-step instructions for setting up the Arduino IDE and programming the ESP32 controller for the 100-panel circular Tetris display.

---

## Hardware Overview

The circular Tetris display consists of:
- **100 LED panels**: 32x16 P10 panels from Meiyad
- **Configuration**: 20 columns × 5 rows (each panel oriented vertically)
- **Controller**: ESP32 development board
- **Panel arrangement**: Panels are connected serially, starting from the bottom of each column, going up to the top, then connecting to the bottom of the next column counterclockwise
- **Control buttons**: Three buttons for game control (Left, Turn, Right)

### Panel Data Flow
```
Column 1: Bottom → Top
         ↓
Column 2: Bottom → Top
         ↓
Column 3: Bottom → Top
... (continues counterclockwise)
```

---

## Software Requirements

- **Arduino IDE**: Version 1.8.x or 2.x
- **ESP32 Board Package**: Version 2.0.2 (CRITICAL - must be this exact version)
- **Custom Library**: DMD32_fast (included in this repository)

---

## Arduino IDE Installation

### Step 1: Download Arduino IDE

1. Go to [https://www.arduino.cc/en/software](https://www.arduino.cc/en/software)
2. Download the appropriate version for your operating system:
   - **Windows**: Windows Installer (recommended)
   - **macOS**: macOS DMG
   - **Linux**: AppImage or package manager version

3. Install the Arduino IDE following the installer instructions

---

## ESP32 Board Setup

### Step 2: Add ESP32 Board Manager URL

1. Open Arduino IDE
2. Go to **File → Preferences** (Windows/Linux) or **Arduino IDE → Settings** (macOS)
3. In the "Additional Boards Manager URLs" field, add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. If there are already URLs in this field, separate them with commas or click the button next to the field to add it on a new line
5. Click **OK**

### Step 3: Install ESP32 Board Package (Version 2.0.2)

⚠️ **CRITICAL**: You MUST install version 2.0.2 specifically. Other versions may not work correctly.

1. Go to **Tools → Board → Boards Manager**
2. In the search box, type: `esp32`
3. Find "esp32 by Espressif Systems"
4. Click on the dropdown menu showing versions
5. **Select version 2.0.2** (NOT the latest version)
6. Click **Install**
7. Wait for installation to complete

### Step 4: Select ESP32 Board

1. Go to **Tools → Board → ESP32 Arduino**
2. Select your specific ESP32 board model. Common options:
   - **ESP32 Dev Module** (most common)
   - **ESP32-WROOM-DA Module**
   - **NodeMCU-32S**
   
   If unsure, try "ESP32 Dev Module" first.

---

## Library Installation

### Step 5: Install DMD32_fast Library

This project uses a custom version of the DMD32 library called `DMD32_fast`. You MUST use this version instead of the standard DMD32 library.

**Method 1: Manual Installation (Recommended)**

1. Locate the `DMD32_fast` folder in this repository
2. Copy the entire `DMD32_fast` folder
3. Paste it into your Arduino libraries folder:
   - **Windows**: `C:\Users\[YourUsername]\Documents\Arduino\libraries\`
   - **macOS**: `~/Documents/Arduino/libraries/`
   - **Linux**: `~/Arduino/libraries/`
4. If the `libraries` folder doesn't exist, create it
5. Restart Arduino IDE

**Method 2: Import ZIP Library**

1. Compress the `DMD32_fast` folder into a ZIP file
2. In Arduino IDE, go to **Sketch → Include Library → Add .ZIP Library**
3. Select the DMD32_fast.zip file
4. Click **Open**

### Verify Library Installation

1. Go to **Sketch → Include Library**
2. Scroll through the list - you should see "DMD32_fast" listed
3. You can also check by going to **File → Examples** and looking for "DMD32_fast" in the list

---

## Uploading the Code

### Step 6: Open the Tetris Sketch

1. Open the file `tetris_final.ino` in Arduino IDE
2. The sketch should open with all its code

### Step 7: Verify the Code

1. Click the **Verify** button (checkmark icon) in the toolbar
2. Wait for compilation to complete
3. Check the output window for "Done compiling" message
4. If there are errors, verify:
   - ESP32 board package version 2.0.2 is installed
   - DMD32_fast library is properly installed
   - Correct board is selected

### Step 8: Connect ESP32

1. Connect your ESP32 board to your computer via USB
2. In Arduino IDE, go to **Tools → Port**
3. Select the port that appears when you connect the ESP32:
   - **Windows**: Usually `COM3`, `COM4`, etc.
   - **macOS**: Usually `/dev/cu.usbserial-XXXX` or `/dev/cu.SLAB_USBtoUART`
   - **Linux**: Usually `/dev/ttyUSB0` or `/dev/ttyUSB1`

### Step 10: Upload the Code

1. Click the **Upload** button (right arrow icon) in the toolbar
2. You should see output indicating:
   ```
   Connecting........_____....._____
   Writing at 0x00001000... (XX %)
   ...
   Leaving...
   Hard resetting via RTS pin...
   ```
3. Wait for "Done uploading" message

⚠️ **If Upload Fails**: 
- Try holding the BOOT button on the ESP32 while clicking Upload
- Release after "Connecting..." appears
- Some ESP32 boards require this for programming

---

## Hardware Connections

### ESP32 to P10 Panel Pin Mapping

The ESP32 connects to the first P10 panel's INPUT connector. Use the following pin connections:

| ESP32 Pin | P10 Panel Pin | Function |
|-----------|---------------|----------|
| GPIO 13   | SCLK         | SPI Clock |
| GPIO 15   | R_DATA       | Red Data |
| GPIO 4    | A            | Row Select A |
| GPIO 16   | B            | Row Select B |
| GPIO 17   | nOE          | Output Enable |
| GPIO 5    | SCLK (Latch) | Latch |
| GND       | GND          | Ground |
| 5V        | VCC          | Power |

### Button Connections

Three buttons are used for game control:

| Button | ESP32 Pin | Function |
|--------|-----------|----------|
| Left   | GPIO 27   | Move piece left |
| Turn   | GPIO 26   | Rotate piece |
| Right  | GPIO 25   | Move piece right |

All buttons should be connected between the GPIO pin and GND (active-low configuration with internal pull-ups enabled).

### Panel-to-Panel Connections

- Each panel has an INPUT and OUTPUT connector
- Connect OUTPUT of one panel to INPUT of the next using gray ribbon cables
- Follow the serial connection pattern: bottom → top within each column
- Last panel of each column connects to first panel of next column (counterclockwise)

---

## Configuration Options

### Display Configuration

In `tetris_final.ino`, you can modify these constants if your setup differs:

```cpp
#define PANEL_HEIGHT 5   // Number of panels vertically (per column)
#define PANEL_WIDTH 20   // Number of panels horizontally (number of columns)
```

### Game Settings

```cpp
#define FALL_TIME 1000   // Milliseconds between automatic drops (lower = faster)
#define SQUARE_SIZE 16   // Size of each Tetris square in pixels
```

### Brightness

In the `setup()` function:
```cpp
DMD_setBrightnessPercent(10);  // Set brightness 0-100%
```

## Additional Notes

- The display is treated as a continuous 160×320 pixel grid (20 panels × 16 pixels × 5 panels × 32 pixels)
- Columns wrap around (circular topology) for piece movement
- Each Tetris square is 16×16 pixels
- Game speed can be adjusted by changing `FALL_TIME` constant