DS18B20 TEMPERATURE SENSOR
==========================

Wiring (your tested 3-wire sensor):
  Red    -> ESP32 3.3V
  Black  -> ESP32 GND
  Yellow -> GPIO4 (DATA)

Required resistor:
  4.7k ohm between DATA/GPIO4 and 3.3V.
  This is the pull-up resistor. Do not omit it.

Libraries:
  - OneWire
  - DallasTemperature

Test:
  1. Upload DS18B20_Test.ino.
  2. Open Serial Monitor at 115200 baud.
  3. Temperature in degrees Celsius should appear once per second.

If the sensor reports -127 C or says it is disconnected, switch off power
and check the DATA wire and 4.7k pull-up connection.
