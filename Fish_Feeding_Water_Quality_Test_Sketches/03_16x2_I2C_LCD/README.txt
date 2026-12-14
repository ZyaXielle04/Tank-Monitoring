16x2 I2C LCD
============

Wiring:
  LCD VCC -> ESP32 3.3V or the voltage required by your specific LCD backpack
             (your previously tested setup should be retained)
  LCD GND -> ESP32 GND
  LCD SDA -> GPIO21
  LCD SCL -> GPIO22

Known setup:
  I2C address = 0x27
  SDA = GPIO21
  SCL = GPIO22

Library:
  Install a LiquidCrystal_I2C library that supports:
    lcd.init();
    lcd.backlight();

Test:
  1. Upload LCD_Test.ino.
  2. The first line should show "LCD TEST OK".
  3. The second line should show an uptime counter.

If the backlight works but characters do not appear, adjust the LCD contrast
potentiometer. If the display is blank, recheck the I2C address and wiring.
