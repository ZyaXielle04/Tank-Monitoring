POWER SYSTEM - ALREADY TESTED
=============================

Project status:
  The user reports that the 3S BMS, XL4015 buck converter, and complete
  power system have already been tested and are working.

This folder is a wiring and safety reference only. There is no Arduino
sketch for a BMS or buck converter because these are power-management
components, not ESP32 peripherals.

Known power path:
  3S battery pack -> 3S BMS protected output P+ / P-
  BMS P+ -> XL4015 IN+
  BMS P- -> XL4015 IN-
  XL4015 OUT+ -> regulated 5V input of ESP32 board (only the board's
                 confirmed 5V/VIN input)
  XL4015 OUT- -> ESP32 GND

Important:
  - Never connect the raw 3S battery voltage directly to ESP32 3V3, 5V,
    GPIO, or analog pins.
  - Measure the XL4015 output with a multimeter before connecting the ESP32.
  - Keep the 12V pump supply path separate from the regulated 5V logic rail.
  - Verify all grounds and connector polarity before powering.
  - Do not change BMS balance wiring unless following the exact BMS
    manufacturer's cell-connection diagram.
  - Disconnect the battery before changing wiring.
  - Stop if the BMS, cells, wires, or buck converter become hot or behave
    unexpectedly.

Recommended final loaded check:
  - Measure 5V rail while ESP32 and sensors are operating.
  - Run the pump separately and watch for ESP32 resets or sensor glitches.
  - Test servo using its own suitable supply.
  - Then test simultaneous operation only after each load works separately.
