# Esp32_DinoGame_I2C_LCDdisplay.
Embedded Chrome Dino runner on ESP32 featuring custom LCD characters, I2C interface, and debounced button input.


> **Live Simulation:** [Play on Wokwi](https://wokwi.com/projects/482764502854765569) 

Features

* **Custom 5x8 LCD Sprites:** Uses CGRAM custom bitmaps for running dinosaurs (`dinoRight`, `dinoLeft`), single and double cacti, flying dragons, and a heart icon.
* **Dynamic Difficulty Scaling:** Starts at `160 ms` frame intervals and accelerates down to `80 ms` as obstacles are cleared.
* **Audio Feedback:** Generates distinct piezo buzzer tones for game start, jumping, every `25 m` milestone, game over, and the ending cutscene.
* **200m Ending Cutscene:** Reaching `200 meters` triggers a custom multi-frame ending animation (`DINO RETURNED...`).
* **Serial Monitor Fallback Mode:** Automatically scans the I2C bus on boot (`115200` baud). If no LCD is detected, the game renders real-time 16x2 ASCII frames in the Serial Monitor and accepts keyboard input to jump.

## Hardware Components

* **Microcontroller:** ESP32 DevKit V1
* **Display:** 16x2 Character LCD with I2C Backpack (`0x27` or `0x3F`)
* **Input:** 2-pin Tactile Push Button
* **Audio:** Piezo Buzzer
* **Simulation:** Wokwi

## Pinout & Wiring

| ESP32 Pin | Component | Connection / Function |
| :--- | :--- | :--- |
| `GPIO 21` (D21) | I2C LCD `SDA` | I2C Data Line |
| `GPIO 22` (D22) | I2C LCD `SCL` | I2C Clock Line |
| `GPIO 4` (D4) | Push Button | Jump Input (connect other leg to `GND`; uses internal pull-up) |
| `GPIO 25` (D25) | Buzzer `(+)` | Audio Tone Output (connect `(-)` to `GND`) |
| `VIN` / `3V3` | I2C LCD `VCC` | Display Power Supply (`5V` recommended for backlight contrast) |
| `GND` | LCD, Button & Buzzer | Common Ground |
