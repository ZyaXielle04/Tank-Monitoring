pH SENSOR KIT
=============

Your terminal labels and wire colors:
  + (red)   -> ESP32 3.3V
  - (black) -> ESP32 GND
  A (blue)  -> GPIO39 (analog input)

Important:
  - Confirm the module is specified for 3.3V operation.
  - Confirm terminal A never exceeds 3.3V at the ESP32 pin.
  - GPIO39 is an input-only ADC pin.
  - Keep the probe connector dry. Rinse the probe with distilled water
    between buffer solutions. Do not wipe or scratch the glass bulb.

Test status:
  You reported that pH sensor response and calibration have been tested and
  are working. This sketch is a raw/voltage monitor for troubleshooting.
  Your actual calibration slope and offset were not available in the notes,
  so this sketch deliberately does not invent a pH conversion formula.

Test:
  1. Upload pH_Raw_Test.ino.
  2. Open Serial Monitor at 115200 baud.
  3. Check that raw ADC and voltage are stable in a buffer solution.
  4. Compare against your recorded calibration results.

Previous preliminary readings (before calibration was confirmed):
  Probe outside liquid: ADC 2380, 2.121 V
  In mineral water:     ADC 1600, 1.554 V

Do not treat the "probe outside liquid" reading as a pH value.
