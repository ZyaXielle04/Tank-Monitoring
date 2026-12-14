void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("ESP32 BASIC TEST");
  Serial.print("Chip model: ");
  Serial.println(ESP.getChipModel());
  Serial.print("CPU frequency: ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");
  Serial.print("Flash size: ");
  Serial.print(ESP.getFlashChipSize() / (1024 * 1024));
  Serial.println(" MB");
  Serial.println("If you can read this, serial communication is working.");
}

void loop() {
  static unsigned long lastPrint = 0;

  if (millis() - lastPrint >= 2000) {
    lastPrint = millis();
    Serial.print("ESP32 is running. Uptime: ");
    Serial.print(millis() / 1000);
    Serial.println(" seconds");
  }
}
