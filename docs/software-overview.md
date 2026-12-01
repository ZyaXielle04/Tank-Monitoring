# Software Overview

## Technology Stack

| Layer | Preferred Technology |
| --- | --- |
| Firmware | Arduino IDE for ESP32 |
| Dashboard | HTML, CSS, JavaScript |
| Backend / IoT Database | Firebase Realtime Database |
| Timekeeping | DS3231 RTC with optional network time sync |

## ESP32 Responsibilities

- Connect to WiFi.
- Connect to Firebase Realtime Database.
- Read pH, turbidity, temperature, food level, solution levels, and battery voltage.
- Read local keypad input.
- Display local status on 16x2 LCD.
- Save and follow feeding schedules.
- Trigger feeder servo at scheduled times.
- Trigger manual feeding when `*` is pressed.
- Delete all local schedules only after confirmation.
- Write live readings, alerts, and hardware status to Firebase.
- Read dashboard-created schedules from Firebase.
- Run optional dosing only within strict safety limits.

## Dashboard Responsibilities

- Display live sensor readings.
- Display alert states from Firebase.
- Display hardware status.
- Display saved schedules.
- Let users create, update, and delete feeding schedules.
- Write dashboard schedule changes to Firebase.
- Show alert history or event log.

## Firebase Responsibilities

- Store latest sensor readings.
- Store current alert states.
- Store schedules created by the dashboard.
- Store hardware status values.
- Optionally store event logs for feeding, dosing, warnings, and system errors.

## Offline Behavior

- ESP32 should continue local feeding schedules using the DS3231 RTC even if WiFi/Firebase is temporarily unavailable.
- Firebase values should sync again after reconnection.
- Dashboard-created schedules should be cached locally on the ESP32 after successful read.

