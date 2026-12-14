#define PH_PIN 39

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PH_PIN, ADC_11db);
  Serial.println("pH SENSOR RAW / VOLTAGE TEST");
}

void loop() {
  uint32_t rawTotal = 0;
  uint32_t mvTotal = 0;

  for (int i = 0; i < 20; i++) {
    rawTotal += analogRead(PH_PIN);
    mvTotal += analogReadMilliVolts(PH_PIN);
    delay(20);
  }

  float rawAverage = rawTotal / 20.0;
  float voltage = (mvTotal / 20.0) / 1000.0;

  Serial.print("Raw ADC: ");
  Serial.print(rawAverage, 1);
  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);
  Serial.println(" V");

  delay(1000);
}
