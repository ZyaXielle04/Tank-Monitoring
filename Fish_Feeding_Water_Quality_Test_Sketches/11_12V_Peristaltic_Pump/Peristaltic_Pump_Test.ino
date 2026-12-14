#define PUMP_CONTROL_PIN 19

// Set true only if the MOSFET module input is active LOW.
const bool PUMP_ACTIVE_LOW = false;

void pumpOn() {
  digitalWrite(PUMP_CONTROL_PIN, PUMP_ACTIVE_LOW ? LOW : HIGH);
}

void pumpOff() {
  digitalWrite(PUMP_CONTROL_PIN, PUMP_ACTIVE_LOW ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(PUMP_CONTROL_PIN, OUTPUT);
  pumpOff();

  Serial.println("12V PERISTALTIC PUMP TEST");
  Serial.println("Pump will run for 2 seconds, then stop for 8 seconds.");
}

void loop() {
  Serial.println("PUMP ON");
  pumpOn();
  delay(2000);

  Serial.println("PUMP OFF");
  pumpOff();
  delay(8000);
}
