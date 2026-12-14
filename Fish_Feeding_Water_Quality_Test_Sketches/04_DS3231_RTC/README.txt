DS3231 REAL-TIME CLOCK
=====================

Wiring:
  DS3231 VCC -> ESP32 3.3V (retain the voltage used in your working setup)
  DS3231 GND -> ESP32 GND
  DS3231 SDA -> GPIO21
  DS3231 SCL -> GPIO22

The LCD and RTC share the same I2C bus:
  SDA = GPIO21
  SCL = GPIO22

Library:
  Install "RTClib" by Adafruit.

Test:
  1. Upload DS3231_Test.ino.
  2. Open Serial Monitor at 115200 baud.
  3. A date and time should print once per second.

Setting the clock:
  If the RTC has lost power, uncomment the rtc.adjust(...) line in setup(),
  upload once, then comment that line again and upload again. Leaving the
  line enabled resets the RTC to the sketch compile time on every reset.
