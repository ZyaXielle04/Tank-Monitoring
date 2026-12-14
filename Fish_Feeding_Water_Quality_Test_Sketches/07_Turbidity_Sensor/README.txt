TURBIDITY SENSOR
================

Wiring based on your successful test:
  Sensor VCC -> ESP32 3.3V
  Sensor GND -> ESP32 GND
  Sensor AO  -> your already-tested analog voltage divider -> GPIO35
  Sensor DO  -> not connected

IMPORTANT ABOUT THE DIVIDER:
  The exact resistor values and connection topology were not captured in the
  project notes. Keep the same divider arrangement that you already tested.
  Do not substitute guessed resistor values or change the divider blindly.
  Before connecting GPIO35, verify with a multimeter that the divider output
  stays within the ESP32 ADC input range (never above 3.3V).

Test:
  1. Upload Turbidity_Test.ino.
  2. Open Serial Monitor at 115200 baud.
  3. Observe average ADC and voltage.
  4. Compare readings in clean water and a safely prepared cloudy sample.
  5. Record readings for later calibration.

This sketch reports raw ADC and voltage. It does not convert the readings to
NTU. NTU calibration requires the sensor's calibration procedure and known
reference samples.
