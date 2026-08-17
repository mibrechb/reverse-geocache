# Reverse Geocache (ESP32)

A small ESP32-based reverse geocache puzzle box based on PlatformIO with the ESP32 Arduino framework.

The box uses GPS to determine its location. When powered on, it guides the player through a short dialogue on a monochrome OLED with a cute animated cat character, checks the current position, and gives feedback on how close the box is to its target. Once the correct location is reached, a servo unlocks the box.

This repository contains the firmware and the project-specific assets used for the build.

<p align="center">
  <img src="pics_20260817.jpg" alt="Reverse Geocache" width="700">
</p>

## Main components

- ESP32-WROOM-32 development board
- 128x64 monochrome I2C OLED
- UART GPS module - Adafruit Ultimate GPS Breakout v3
- GH-S37D micro servo
- Pololu Mini Pushbutton Power Switch LV
- Adafruit bq25185 USB/DC/Solar charger with 3.3V buck
- LiPo battery
- 3D-printed enclosure and lock parts

The physical build is fairly custom, so this repository is intended more as a project overview and firmware reference than as a fully reproducible step-by-step build guide.

## How it works

A single button is used to power the box on and interact with the dialogue.

On startup, the ESP32 shows an animated cat character and short instructions. The GPS then searches for a fix and the firmware compares the current position with the configured target location.

Depending on the result, the box either:

- shows the distance to the target,
- asks the player to try again somewhere else,
- or unlocks the box when the target is reached.

The firmware can also keep an attempt history and limit the number of tries.

## Configuration mode

Holding the button during startup opens a Wi-Fi configuration mode.

From the local web page, the main project settings can be changed, including:

- target location
- language (german/english)
- attempt limits
- servo lock and unlock positions
- basic servo testing

The device creates its own local access point for configuration.

## Hardware connections

The firmware currently uses:

```text
GPS TX        -> GPIO16
GPS RX        -> GPIO17
OLED SDA      -> GPIO21
OLED SCL      -> GPIO22
Pololu OFF    -> GPIO25
Servo signal  -> GPIO26
Button sense  -> GPIO27
```

The OLED is connected over I2C and the GPS over UART.

## Power arrangement

The LiPo is connected to the Adafruit charger.

The charger's regulated 3.3V output feeds the Pololu power switch, which powers the ESP32, OLED, and GPS.

The servo is powered separately from the charger's load output so it has enough voltage for reliable movement.

The Pololu switch allows the ESP32 to shut the main electronics down in software after an attempt or after the box has been opened. This allows the project to use minimal power in off mode.