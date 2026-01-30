# 100-Panel Circular Tetris

This document walks through how to get Tetris playing on a cylindrical screen composed of 100 LED boards.

## Hardware Setup

TODO: image of setup

Here is the Tetris board setup. Each LED board is a 32x16 P10 panel from Meiyad. There are 20 columns of 5 panels each, where each panel is oriented vertically. The panels are connected serially starting from the bottom: the data flow travels from the bottom panel of a column to the top, and the top-most panel is connected back down to the bottom panel of the next column counterclockwise.

Each panel has a IN pinout and an OUT pinout; panels connected serially have one OUT pinout connected to the next IN pinout with gray ribbon cables. The ESP32 controller is connected to the IN pinout of the very first panel. Here is the pinout diagram from the ESP32 to the P10 input pins. 

## Software Setup

1. Download the Arduino IDE.
2. 
3.

ESP board version 2.0.2

