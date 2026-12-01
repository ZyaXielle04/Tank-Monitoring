# Hardware Overview

## Main Controller

| Component | Quantity | Purpose |
| --- | ---: | --- |
| ESP32 Dev Board | 1 | Main controller, WiFi connection, Firebase communication, sensor reading, and actuator control. |
| RTC DS3231 | 1 | Keeps accurate feeding schedules when WiFi is unavailable. |

## Sensors

| Component | Quantity | Purpose |
| --- | ---: | --- |
| pH Sensor + Module | 1 | Measures acidity/alkalinity of the water. |
| Turbidity Sensor Module | 1 | Measures water clarity. |
| DS18B20 Waterproof Temperature Sensor | 1 | Measures water temperature. |
| HC-SR04 Ultrasonic Sensor | 1 | Estimates fish food container level. |
| Liquid Level Sensor | 2 | Measures pH solution and turbidity solution bottle levels. |

## Actuators and User Interface

| Component | Quantity | Purpose |
| --- | ---: | --- |
| Micro Servo | 1 | Opens and closes the feeder gate. |
| Micro Servo or Peristaltic Pump | 2 | Optional pH and turbidity dosing control. |
| 16x2 LCD + I2C Module | 1 | Local display for status and keypad operations. |
| 4x4 Matrix Keypad | 1 | Local schedule entry, manual feed, and delete schedule controls. |

## Power Components

| Component | Quantity | Purpose |
| --- | ---: | --- |
| 18650 Li-ion Batteries | 3 | 3S backup/system power source. |
| 3S BMS / Protection Board | 1 | Battery protection and balancing. |
| 12.6V Li-ion Charger | 1 | Correct charger for a 3S Li-ion battery pack. |
| XL4015 DC-DC Buck Converter 5A | 1 | Steps battery voltage down to stable 5V. |
| Relay Module | 1 | Optional failover or switching control. |

## Power Design Notes

- Use 3x 18650 cells in series: 11.1V nominal, 12.6V fully charged.
- Do not use TP4056 for this setup because TP4056 is intended for 1S/3.7V charging.
- Use a 3S BMS, 12.6V Li-ion charger, and XL4015 buck converter adjusted to 5V.
- Use a 5A buck converter because servos and pumps can draw high current.
- Keep motor/pump current paths physically separated from sensitive analog sensor wiring where possible.


