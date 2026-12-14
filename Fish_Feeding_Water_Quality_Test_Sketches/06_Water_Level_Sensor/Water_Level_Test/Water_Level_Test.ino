#define WATER_LEVEL_PIN 34

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(WATER_LEVEL_PIN, ADC_11db);
  Serial.println("WATER LEVEL SENSOR TEST");
}

void loop() {
  int rawValue = analogRead(WATER_LEVEL_PIN);
  int milliVolts = analogReadMilliVolts(WATER_LEVEL_PIN);

  Serial.print("Raw ADC: ");
  Serial.print(rawValue);
  Serial.print(" | Approx voltage: ");
  Serial.print(milliVolts);
  Serial.println(" mV");

  if (rawValue > 2000) {
    Serial.println("Status: WET / WATER DETECTED");
  } else {
    Serial.println("Status: DRY / LOW WATER");
  }

  Serial.println("-------------------------");
  delay(1000);
}
