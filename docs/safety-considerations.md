# Safety Considerations

## Dosing Risk

Automatic pH and turbidity correction is the riskiest part of the system. It should be added only after sensor monitoring, alerts, feeding, Firebase sync, and dashboard visibility are stable.

## Dosing Safety Limits

Recommended controls:

- Dosing disabled by default.
- Small dose amount per activation.
- Long wait time before sensor re-check.
- Maximum number of doses per hour.
- Maximum number of doses per day.
- Minimum solution bottle level required before dosing.
- Manual override to disable dosing.
- Event log entry for every dosing action.
- Alert if repeated dosing does not improve readings.

## pH Correction Notes

- pH changes can stress or kill fish if correction is too fast.
- Calibrate pH sensor before relying on readings.
- Validate readings with known buffer solutions.
- Use species-specific safe pH ranges.
- Dosing should never continue without a fresh sensor reading.

## Turbidity Correction Notes

Turbidity is not always solved by adding a chemical solution. Depending on the real tank design, turbidity response may be:

- Dashboard alert only.
- Filtration or water circulation control.
- Water-cleaning maintenance prompt.
- Carefully controlled dosing if a validated treatment method exists.

## Electrical Safety

- Keep mains charging circuits away from water.
- Use insulated enclosures.
- Use strain relief for cables.
- Keep the battery protected by the 3S BMS.
- Verify buck converter voltage before connecting ESP32.
- Do not exceed ESP32 ADC voltage limits.

## Animal Safety

- Test the feeder outside the tank before using it with fish.
- Confirm each feeding event dispenses a controlled amount.
- Prevent repeated feeding caused by reboot loops.
- Store the last feeding time to avoid duplicate feed events.
- Keep all solutions labeled and physically separated from fish food.


