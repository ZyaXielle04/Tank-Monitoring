12V PERISTALTIC PUMP
====================

This sketch controls the pump through a MOSFET module. Never connect the
pump directly to an ESP32 GPIO.

Control wiring:
  ESP32 GPIO19 -> MOSFET module control input
  ESP32 GND    -> MOSFET control GND / common ground

Power/load wiring:
  Use the actual power and load terminal labels on your MOSFET module.
  The pump receives 12V from the protected 12V supply rail.
  The MOSFET switches the pump current according to the module's design.
  The pump supply return and ESP32 ground must share a common reference
  where required by the module's control interface.

IMPORTANT:
  - Confirm the pump's rated voltage and current.
  - Confirm the MOSFET module's voltage/current rating.
  - Confirm the module accepts 3.3V control logic.
  - Confirm whether the module is active HIGH or active LOW.
  - If active LOW, set PUMP_ACTIVE_LOW to true.
  - Ensure a suitable flyback diode / inductive-load protection is fitted
    unless the driver already provides it.
  - Do not run the pump dry. Use a small container of water for the test.
  - Secure inlet and outlet tubing before powering the pump.
  - Keep liquid away from the ESP32 and exposed electrical connections.

Test:
  1. Prime the pump and place the inlet tube in clean water.
  2. Place the outlet tube into a separate container.
  3. Upload Peristaltic_Pump_Test.ino.
  4. The pump should run for 2 seconds and remain off for 8 seconds.
  5. Check flow direction, leakage, noise, and whether the driver heats up.
  6. Measure the delivered volume over a known number of cycles.

The 2-second ON / 8-second OFF timing is only a bench-test pattern.
It is not a dosing calibration. Do not use it as an aquarium dosing schedule.
