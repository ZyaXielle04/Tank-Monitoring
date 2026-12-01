# Dashboard setup

The dashboard uses HTML, CSS and browser JavaScript modules, with no build step.

## Preview
Serve the repository with VS Code Live Server (open dashboard/index.html and choose Open with Live Server), or any local HTTP server. Do not use file:// URLs. Demo mode is enabled initially. Demo readings refresh every 15 seconds. Use the scenario selector to preview normal, warning, or offline conditions. Demo schedules are stored locally in this browser; Reset demo restores the samples. Activity is held in memory. No demo interaction sends commands to a device.

## Connect Firebase
1. Create a Firebase project and register a Web app.
2. Create a Realtime Database. Copy its actual databaseURL.
3. In Authentication > Sign-in method, enable Email/Password for the web dashboard and Anonymous for the ESP32.
4. Add your development/hosting domain in Authentication > Settings > Authorized domains if needed.
5. Paste the web app configuration into dashboard/firebase-config.js and set demoMode to false.
6. Open the dashboard and create or sign in to its email/password account. Copy the full UID displayed in Prototype status. Deploy database rules after replacing REPLACE_WITH_DASHBOARD_USER_UID with that UID and REPLACE_WITH_ESP32_ANONYMOUS_UID with the ESP32's anonymous-auth UID. Never place a service account key in the web app.
7. Optionally import firebase/realtime-database-schema.json as sample data. Its timestamp is historical; fresh telemetry must include a current lastUpdated value.

The rules allow only the selected email/password dashboard user to read data and edit schedules. The selected anonymous ESP32 identity may publish telemetry, alerts, hardware status, and events, and may read schedules. Do not use global auth != null write rules for hardware controls.

Schedules use the existing root schedules/{id} structure with time ("08:00 AM"), enabled (boolean), and source ("dashboard"). Times are daily Asia/Manila times; firmware must interpret this timezone and prevent duplicate feeding. Dashboard save success means database acknowledgment, not completed device feeding.

Readings use sensorData with ph, temperature, turbidity, foodLevel, phSolutionLevel, turbiditySolutionLevel, lastUpdated. Use epoch milliseconds or an ISO timestamp with timezone. Events use message and timestamp; keep the timestamp type consistent across events for chronological queries. Alerts use the existing status fields. No manual feeding, automatic dosing, or component control is implemented.

Reference pH and temperature ranges come from the project plan and require tank/species calibration. Turbidity is shown without a safety classification until a baseline is established.

Firebase APIs: https://firebase.google.com/docs/auth/web/anonymous-auth and https://firebase.google.com/docs/database/web/read-and-write


## Component reference
Displayed data follows docs/hardware-overview.md:
- pH sensor/module: pH.
- DS18B20: water temperature in Celsius.
- Turbidity module: turbidity; NTU requires calibrated firmware conversion.
- HC-SR04: estimated food container fill, not tank water level.
- Two liquid level sensors: pH and turbidity solution levels. Numeric 0–100 values show a fill bar; strings Low, Available, or Empty show discrete states without a percentage.
- Battery voltage and remaining charge are not monitored: no battery voltage sensor is installed. The power panel shows hardware specifications only.
- hardwareStatus/controller, feeder, rtc, wifi, lcd, keypad: firmware-reported component states. Missing states show Not reported, and stale telemetry shows No fresh report.
- The two optional dosing actuators and relay remain deferred. BMS, charger, and buck converter are reference hardware, with no inferred charge/protection/regulator telemetry.

Demo values and component reports are simulated. Firebase setup remains deferred.

## Philippine time
The live clock and next-feeding countdown refresh every second using Asia/Manila (UTC+8), regardless of the browser timezone. New schedule input starts at the current PH time; saved daily feeding times stay fixed. Sensor and activity timestamps retain their recorded instant and display in PH time with seconds. Telemetry timestamps must be epoch milliseconds or ISO strings with an explicit timezone; ambiguous timezone-free strings are rejected. Time uses the computer clock. Demo readings refresh every 15 seconds.
