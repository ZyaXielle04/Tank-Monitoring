# Automatic Fish Feeding and Water Quality Monitoring System

Documentation and implementation plan for an ESP32-based automatic fish feeding and water quality monitoring system with a Firebase Realtime Database dashboard.

## Project Goals

- Feed fish automatically using saved schedules.
- Allow schedules to be created from the web dashboard or local LCD/keypad.
- Support manual and emergency feeding from the keypad.
- Monitor pH, turbidity, temperature, food level, solution levels, battery level, and hardware status.
- Display live readings, saved schedules, hardware status, and alerts through a web dashboard.
- Replace SIM800L/SMS alerts with Firebase-backed dashboard alerts.
- Add optional automatic dosing only after monitoring is stable and safety limits are validated.

## Documentation Map

- [Project Structure](docs/project-structure.md)
- [Hardware Overview](docs/hardware-overview.md)
- [Software Overview](docs/software-overview.md)
- [Firebase Schema](docs/firebase-schema.md)
- [Dashboard Features](docs/dashboard-features.md)
- [ESP32 Firmware Plan](docs/esp32-firmware-plan.md)
- [Wiring Notes](docs/wiring-notes.md)
- [Safety Considerations](docs/safety-considerations.md)
- [Testing Checklist](docs/testing-checklist.md)
- [Milestone Plan](docs/milestone-plan.md)

## Core System Flow

1. Sensors collect water quality, level, battery, and component status data.
2. ESP32 reads and processes sensor values.
3. ESP32 controls feeder servo and optional dosing pumps or dosing servos.
4. ESP32 writes live readings and alerts to Firebase.
5. Web dashboard reads Firebase and displays readings, schedules, hardware status, and warnings.
6. User sets feeding schedules through the dashboard or local keypad.
7. ESP32 reads dashboard schedules from Firebase and follows local schedules using the RTC.

## Alert Strategy

SIM800L is intentionally excluded. Alerts are handled through Firebase and displayed on the dashboard as alert cards, status labels, and an alert log.

