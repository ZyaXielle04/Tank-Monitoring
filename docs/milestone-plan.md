# Milestone-Based Development Plan

## Milestone 1: Project Setup

Goals:

- Prepare Arduino IDE for ESP32.
- Create Firebase project and Realtime Database.
- Confirm basic WiFi and Firebase connectivity.

Deliverables:

- ESP32 connects to WiFi.
- ESP32 writes a test value to Firebase.
- Dashboard can read a test value from Firebase.

## Milestone 2: Sensor Validation

Goals:

- Test each sensor individually.
- Record calibration notes.
- Decide safe threshold values.

Deliverables:

- Temperature reading is stable.
- pH sensor is calibrated.
- Turbidity baseline is recorded.
- Food, solution, and battery level readings are mapped to percentages.

## Milestone 3: Local Interface

Goals:

- Test LCD and keypad.
- Implement keypad schedule input.
- Implement delete-all confirmation flow.

Deliverables:

- LCD shows current mode/status.
- Keypad can create a schedule.
- `*` triggers manual feed.
- `#` confirmation flow works correctly.

## Milestone 4: Feeding Control

Goals:

- Test feeder servo.
- Implement RTC-based feeding logic.
- Prevent duplicate feeding events.

Deliverables:

- Feeder activates at scheduled times.
- Manual feed works.
- Feeding events are logged locally or to Firebase.

## Milestone 5: Firebase Sync

Goals:

- Send live sensor data to Firebase.
- Send alert states to Firebase.
- Read dashboard schedules from Firebase.

Deliverables:

- Firebase contains current sensor readings.
- Firebase contains current alerts.
- ESP32 follows schedules created from dashboard.

## Milestone 6: Dashboard

Goals:

- Build HTML/CSS/JavaScript dashboard.
- Display readings, alerts, schedules, and hardware status.
- Add schedule management controls.

Deliverables:

- Dashboard shows live monitoring cards.
- Dashboard shows alert cards/log.
- Dashboard can create, edit, disable, and delete schedules.

## Milestone 7: Monitoring Expansion

Goals:

- Add food, solution, battery, and hardware status monitoring.
- Improve stale data detection.

Deliverables:

- Low food alert works.
- Low solution alerts work.
- Low battery alert works.
- Hardware status panel works.

## Milestone 8: Optional Dosing

Goals:

- Add automatic dosing only after monitoring is stable.
- Apply strict dosing safety limits.
- Validate dosing behavior without fish first.

Deliverables:

- Dosing disabled by default.
- Small-dose logic works.
- Cooldowns and daily limits work.
- Dashboard logs every dosing action.

## Milestone 9: Full System Test

Goals:

- Test complete system over multiple feeding cycles.
- Confirm recovery from WiFi loss and power interruptions.
- Validate dashboard accuracy.

Deliverables:

- System runs through full daily schedule.
- Alerts appear correctly.
- No duplicate feeding after reboot.
- Final project documentation is updated with actual wiring and calibration values.

