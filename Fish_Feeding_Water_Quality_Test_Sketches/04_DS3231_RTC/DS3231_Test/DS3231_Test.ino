#include <Wire.h>
#include <RTClib.h>

RTC_DS3231 rtc;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  if (!rtc.begin()) {
    Serial.println("DS3231 not detected. Check SDA, SCL, VCC, and GND.");
    while (true) {
      delay(100);
    }
  }

  if (rtc.lostPower()) {
    Serial.println("RTC lost power. Set the clock using rtc.adjust().");
  }

  // To set the RTC to the sketch compile time, uncomment the next line,
  // upload once, then comment it again and upload again.
  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  Serial.println("DS3231 detected.");
}

void loop() {
  DateTime now = rtc.now();

  char buffer[24];
  snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
           now.year(), now.month(), now.day(),
           now.hour(), now.minute(), now.second());

  Serial.println(buffer);
  delay(1000);
}
