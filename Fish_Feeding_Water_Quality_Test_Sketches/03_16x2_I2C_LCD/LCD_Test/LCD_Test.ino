#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("LCD TEST OK");

  lcd.setCursor(0, 1);
  lcd.print("ESP32 I2C 0x27");
}

void loop() {
  static unsigned long lastUpdate = 0;
  static unsigned long seconds = 0;

  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    seconds++;

    lcd.setCursor(0, 1);
    lcd.print("Uptime: ");
    lcd.print(seconds);
    lcd.print("s   ");
  }
}
