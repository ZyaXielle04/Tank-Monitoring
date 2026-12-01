export const PH_TIME_ZONE = "Asia/Manila";
const timestampFormat = new Intl.DateTimeFormat("en-PH", {
  timeZone: PH_TIME_ZONE,
  year: "numeric",
  month: "short",
  day: "numeric",
  hour: "numeric",
  minute: "2-digit",
  second: "2-digit",
  hour12: true,
});
const timePartsFormat = new Intl.DateTimeFormat("en-GB", {
  timeZone: PH_TIME_ZONE,
  hour: "2-digit",
  minute: "2-digit",
  second: "2-digit",
  hourCycle: "h23",
});
export const dateOf = (value) =>
  typeof value === "number"
    ? new Date(value)
    : typeof value === "string" && /(?:Z|[+-]\d{2}:?\d{2})$/i.test(value)
      ? new Date(value)
      : new Date(NaN);
export function formatDate(value) {
  const date = dateOf(value);
  return Number.isFinite(date.getTime())
    ? timestampFormat.format(date) + " · PH (UTC+8)"
    : "No timestamp";
}
export function phTime(now = new Date()) {
  const parts = Object.fromEntries(
    timePartsFormat.formatToParts(now).map((part) => [part.type, part.value]),
  );
  return {
    input: parts.hour + ":" + parts.minute,
    seconds:
      Number(parts.hour) * 3600 +
      Number(parts.minute) * 60 +
      Number(parts.second),
  };
}
export function nextFeeding(schedules, minutes, now = new Date()) {
  const current = phTime(now).seconds;
  return schedules
    .map((item) => ({
      ...item,
      wait: (minutes(item.time) * 60 - current + 86400) % 86400 || 86400,
      tomorrow: minutes(item.time) * 60 <= current,
    }))
    .sort((a, b) => a.wait - b.wait)[0];
}
