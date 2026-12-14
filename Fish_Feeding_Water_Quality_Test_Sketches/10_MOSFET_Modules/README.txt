MOSFET MODULES (TWO)
===================

ESP32 control wiring:
  MOSFET module 1 control input -> GPIO19
  MOSFET module 2 control input -> GPIO23
  Module control GND             -> ESP32 GND

IMPORTANT:
  MOSFET modules do not all use the same terminal layout. Read the labels
  printed on each of your modules and use that module's own pinout.
  This guide does not assume that a module has a particular VCC, GND, SIG,
  VIN, OUT, or load-terminal arrangement.

Before connecting a pump:
  1. Identify the module's control input and power/load terminals.
  2. Confirm the module supports 3.3V logic from the ESP32.
  3. Confirm its voltage and current ratings exceed the pump requirements.
  4. Confirm whether the module input is active HIGH or active LOW.
  5. Set the ACTIVE_LOW constants in the sketch accordingly.
  6. First test the control signal with a safe low-voltage indicator/load
     appropriate for the module. Do not connect the pump until pinout and
     ratings are verified.

Library:
  No extra library.

Test:
  Upload MOSFET_Module_Test.ino and open Serial Monitor at 115200 baud.
  The sketch activates module 1, then module 2, then turns both off.

Motor protection:
  A DC pump is an inductive load. Ensure suitable flyback protection is
  present. Add a correctly rated diode across the motor if the MOSFET
  module does not already provide appropriate protection.
