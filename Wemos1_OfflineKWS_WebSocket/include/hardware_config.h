#pragma once

// GPIO2 / D4: the built-in Wemos D1 mini LED is active LOW.
// If LED #1 is an *external* LED wired from D4 through a resistor to GND,
// change this to false to match an active-HIGH LED.
constexpr bool LED1_ACTIVE_LOW = true;

// Preserve the wiring behavior from Lab_1_var3.ino: a button connected to D7
// with an EXTERNAL pull-down resistor, pressed state HIGH.
// If your button instead connects D7 to GND with no external resistor,
// change this to true (INPUT_PULLUP + pressed state LOW).
constexpr bool BUTTON_TO_GND_USE_PULLUP = false;

