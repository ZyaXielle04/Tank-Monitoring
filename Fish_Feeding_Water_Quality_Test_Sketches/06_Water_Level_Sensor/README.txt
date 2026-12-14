WATER-LEVEL SENSOR
==================

Your tested sensor has three wires:
  Red   -> ESP32 3.3V
  Black -> ESP32 GND
  Green -> GPIO34 (analog signal)

Previously observed on your sensor:
  Dry / not soaked = 0
  Wet / soaked     = 4095

The sketch uses 2000 as a starting threshold based on those observations.
This threshold may need adjustment for the final tank installation.

Test:
  1. Upload Water_Level_Test.ino.
  2. Open Serial Monitor at 115200 baud.
  3. Observe the reading while dry.
  4. Carefully wet the sensing area and observe the reading.
  5. Confirm the status changes from DRY to WET.

GPIO34 is input-only, which is suitable for analog sensing.
