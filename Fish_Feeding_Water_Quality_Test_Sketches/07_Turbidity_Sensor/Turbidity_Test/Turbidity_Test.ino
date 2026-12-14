
#define TURBIDITY_PIN 35

// Sampling configuration
#define SAMPLE_COUNT 50
#define SAMPLE_DELAY 10

// DFRobot DFR0051 V2
const float DIVIDER_RATIO = 5.0;

// Provisional calibration parameters
// Clean tap water reference: 2.875V = 5 NTU
const float CAL_A = -1000.0;
const float CAL_B = 2880.0;

// ESP32 ADC input voltage limits
const float MIN_VALID_VOLTAGE = 0.0;
const float MAX_VALID_VOLTAGE = 3.3;

// Sensor AO voltage limit
const float MAX_SENSOR_VOLTAGE = 5.0;

void setup() {
  Serial.begin(115200);

  analogReadResolution(12);
  analogSetPinAttenuation(TURBIDITY_PIN, ADC_11db);

  delay(1000);

  Serial.println("================================");
  Serial.println("SEN0189 TURBIDITY MONITOR");
  Serial.println("================================");
}

void loop() {
  uint64_t rawTotal = 0;
  uint64_t mvTotal = 0;

  // Collect ADC samples
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    rawTotal += analogRead(TURBIDITY_PIN);
    mvTotal += analogReadMilliVolts(TURBIDITY_PIN);
    delay(SAMPLE_DELAY);
  }

  float rawAverage =
      rawTotal / (float)SAMPLE_COUNT;

  // Voltage at ESP32 GPIO35
  float dividerVoltage =
      (mvTotal / (float)SAMPLE_COUNT) / 1000.0;

  // Reconstruct SEN0189 analog output voltage
  float sensorVoltage =
      dividerVoltage * DIVIDER_RATIO;

  Serial.println("--------------------------------");

  Serial.print("Average ADC: ");
  Serial.println(rawAverage, 1);

  Serial.print("ESP32 Voltage: ");
  Serial.print(dividerVoltage, 3);
  Serial.println(" V");

  Serial.print("Sensor AO Voltage: ");
  Serial.print(sensorVoltage, 3);
  Serial.println(" V");

  // Validate voltage
  if (dividerVoltage < MIN_VALID_VOLTAGE ||
      dividerVoltage > MAX_VALID_VOLTAGE ||
      sensorVoltage > MAX_SENSOR_VOLTAGE) {

    Serial.println("STATUS: INVALID VOLTAGE");
    Serial.println("Check sensor wiring and voltage divider.");

  } else {

    // Calculate provisional turbidity
    float estimatedNTU =
        CAL_A * sensorVoltage + CAL_B;

    // Prevent negative NTU
    if (estimatedNTU < 0.0) {
      estimatedNTU = 0.0;
    }

    Serial.print("Estimated Turbidity: ");
    Serial.print(estimatedNTU, 2);
    Serial.println(" NTU");

    Serial.println("STATUS: SENSOR READING VALID");
  }

  delay(1000);
}
