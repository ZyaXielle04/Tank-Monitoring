#define MOSFET_1_PIN 19
#define MOSFET_2_PIN 23

// Change to true only if your actual module turns ON when its input is LOW.
const bool MOSFET_1_ACTIVE_LOW = false;
const bool MOSFET_2_ACTIVE_LOW = false;

void setOutput(byte pin, bool on, bool activeLow) {
  digitalWrite(pin, (on ^ activeLow) ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);

  pinMode(MOSFET_1_PIN, OUTPUT);
  pinMode(MOSFET_2_PIN, OUTPUT);

  setOutput(MOSFET_1_PIN, false, MOSFET_1_ACTIVE_LOW);
  setOutput(MOSFET_2_PIN, false, MOSFET_2_ACTIVE_LOW);

  Serial.println("MOSFET MODULE CONTROL TEST");
}

void loop() {
  Serial.println("MOSFET 1 ON, MOSFET 2 OFF");
  setOutput(MOSFET_1_PIN, true, MOSFET_1_ACTIVE_LOW);
  setOutput(MOSFET_2_PIN, false, MOSFET_2_ACTIVE_LOW);
  delay(2000);

  Serial.println("MOSFET 1 OFF, MOSFET 2 ON");
  setOutput(MOSFET_1_PIN, false, MOSFET_1_ACTIVE_LOW);
  setOutput(MOSFET_2_PIN, true, MOSFET_2_ACTIVE_LOW);
  delay(2000);

  Serial.println("BOTH OFF");
  setOutput(MOSFET_1_PIN, false, MOSFET_1_ACTIVE_LOW);
  setOutput(MOSFET_2_PIN, false, MOSFET_2_ACTIVE_LOW);
  delay(2000);
}
