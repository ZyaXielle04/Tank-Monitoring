import { firebaseConfig } from "./firebase-config.js";
import { dateOf, formatDate, phTime, nextFeeding } from "./time.js";

const $ = (id) => document.getElementById(id);
const OK = ["Normal", "Working", "Online", "Connected"];
const MOCK_KEY = "aquasense.mock.schedules.v2";
const RANGES = { ph: [6, 6.5, 8.5, 9], temperature: [22, 24, 30, 32] };
const METRICS = [
  ["ph", "pH level", "", "6.5–8.5 reference", "◉", "pH sensor + module"],
  ["temperature", "Water temperature", "°C", "24–30 °C reference", "♧", "DS18B20 waterproof sensor"],
  ["turbidity", "Turbidity", "NTU", "Needs calibration to NTU", "≋", "Turbidity sensor module"],
];
const HARDWARE = [
  ["controller", "ESP32 Dev Board", "Main controller"],
  ["feeder", "Micro servo", "Feeder gate"],
  ["rtc", "DS3231 RTC", "Local feeding clock"],
  ["wifi", "ESP32 Wi-Fi", "Network connection"],
  ["lcd", "16×2 LCD + I2C", "Local display"],
  ["keypad", "4×4 keypad", "Local schedule input"],
];

const empty = () => ({ sensorData: {}, alerts: {}, schedules: {}, events: {}, hardwareStatus: {} });
let state = empty();
let mode = "none"; // none | mock | live
let filter = "all";
let auth, authApi, db, api, user;
let connected = false, pending = false, serverOffset = 0;
const STALE_MS = 10000;  // no update for this long = device offline
let deviceId = null, selectAfter = null, devices = {};
let userUnsubs = [], deviceUnsubs = [];

const esc = (v) =>
  String(v ?? "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[c]);
const num = (v) => typeof v === "number" && Number.isFinite(v);
const base = () => `devices/${deviceId}/`;
// serverOffset corrects for this computer's clock being off from Firebase's clock.
const stale = () => {
  const now = mode === "mock" ? Date.now() : Date.now() + serverOffset;
  const age = now - dateOf(state.sensorData.lastUpdated).getTime();
  return !Number.isFinite(age) || age > STALE_MS || age < -STALE_MS;
};
const reachable = () => mode === "mock" || (mode === "live" && connected);
const unavailable = () => !reachable() || stale();

function toast(message) {
  $("toast").textContent = message;
  $("toast").hidden = false;
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => ($("toast").hidden = true), 6000);
}

function status(key, v) {
  if (unavailable() || !num(v)) return ["offline", "No fresh data"];
  const r = RANGES[key];
  if (!r) return ["", "Reference reading"];
  if (v < r[0] || v > r[3]) return ["danger", "Outside range"];
  if (v < r[1] || v > r[2]) return ["warning", "Check reading"];
  return ["", "In range"];
}

function minutes(time) {
  const m = /^(0?[1-9]|1[0-2]):([0-5][0-9]) (AM|PM)$/.exec(time || "");
  return m ? ((Number(m[1]) % 12) + (m[3] === "PM" ? 12 : 0)) * 60 + Number(m[2]) : 1440;
}

function show(view) {
  $("auth-gate").hidden = view !== "auth";
  $("prototype-setup").hidden = view !== "pair";
  $("overview").hidden = view !== "dash";
  $("pair-back").hidden = !(mode !== "none" && view === "pair");
}

/* ---------- Rendering ---------- */

function render() {
  renderSummary();
  renderMetrics();
  renderHardware();
  renderSchedules();
  renderActivity();
  $("connection-status").textContent =
    mode === "mock" ? "● Proto mock" : !connected ? "○ No connection" : stale() ? "○ Device offline" : "● Device online";
  if (mode !== "none") setNotice();
  $("updated").textContent = (stale() ? "Stale · " : "Updated · ") + formatDate(state.sensorData.lastUpdated);
  setBusy(pending);
}

function renderSummary() {
  const active = Object.values(state.schedules).filter((s) => s.enabled === true && minutes(s.time) < 1440);
  const next = nextFeeding(active, minutes);
  $("next-feed").textContent = next ? next.time : "No active schedule";
  $("next-feed-detail").textContent = next
    ? `${next.tomorrow ? "Tomorrow" : "Today"} · in ${Math.floor(next.wait / 3600)}h ${Math.floor((next.wait % 3600) / 60)}m ${next.wait % 60}s`
    : "Add or enable a daily feeding time";
  $("schedule-count").textContent = `${active.length} active ${active.length === 1 ? "time" : "times"}`;
  const attention =
    Object.values(state.alerts).some((v) => !OK.includes(v)) ||
    ["ph", "temperature"].some((k) => ["danger", "warning"].includes(status(k, state.sensorData[k])[0]));
  $("tank-condition").textContent = unavailable() ? "Waiting for fresh data" : attention ? "Needs attention" : "Readings in range";
  $("tank-description").textContent = unavailable()
    ? "Check when the device last reported"
    : attention ? "Review the alerts below" : "pH and temperature are within reference ranges";
}

function renderMetrics() {
  $("metrics").innerHTML = METRICS.map(([key, label, unit, ref, icon, sensor]) => {
    const v = state.sensorData[key];
    const [kind, msg] = status(key, v);
    return `<article class="metric"><div class="metric-top">${label}<span class="metric-icon">${icon}</span></div>
      <div class="value">${num(v) ? v.toFixed(key === "turbidity" ? 0 : 1) : "—"}<small>${unit}</small></div>
      <div class="metric-foot"><span class="state ${kind}">${msg}</span><span>${ref}</span></div>
      <p class="sensor-source">${sensor}</p></article>`;
  }).join("");
}

function renderHardware() {
  $("hardware-list").innerHTML = HARDWARE.map(([key, label, purpose]) => {
    const r = state.hardwareStatus[key];
    const known = typeof r === "string" && r.trim().length > 0;
    const value = unavailable() ? "No fresh report" : known ? r : "Not reported";
    const kind = unavailable() || !known ? "offline" : ["Fault", "Danger"].includes(value) ? "danger" : [...OK, "Idle"].includes(value) ? "" : "warning";
    return `<article class="hardware-item"><div><strong>${label}</strong><small>${purpose}</small></div><span class="state ${kind}">${esc(value)}</span></article>`;
  }).join("");
}

function renderSchedules() {
  const entries = Object.entries(state.schedules).sort((a, b) => minutes(a[1].time) - minutes(b[1].time));
  $("schedule-list").innerHTML = entries.length
    ? entries.map(([id, s]) => {
        const on = s.enabled === true;
        return `<div class="schedule-row ${on ? "" : "is-paused"}"><strong>${esc(s.time)}</strong>
          <small>Daily · set from ${esc(s.source || "device")}</small>
          <button class="secondary" data-action="toggle" data-id="${esc(id)}" aria-pressed="${on}">${on ? "Enabled" : "Paused"}</button>
          <button class="secondary" data-action="edit" data-id="${esc(id)}">Edit</button>
          <button class="secondary" data-action="delete" data-id="${esc(id)}">Delete</button></div>`;
      }).join("")
    : '<p class="muted">No feeding times yet. Add your first one above.</p>';
}

function renderActivity() {
  const alerts = Object.entries(state.alerts).filter(([, v]) => typeof v === "string" && !OK.includes(v));
  $("alerts").innerHTML =
    (!stale() && !alerts.length ? '<div class="alert good">No active alerts.</div>' : "") +
    (stale() ? '<div class="alert">Waiting for fresh sensor data. The readings shown may be out of date.</div>' : "") +
    alerts.map(([k, v]) => `<div class="alert">${esc(k.replace(/Status$/, "").replace(/([A-Z])/g, " $1"))}: ${esc(v)}</div>`).join("");

  const events = Object.values(state.events)
    .filter((e) => filter === "all" || e.type === filter)
    .sort((a, b) => dateOf(b.timestamp) - dateOf(a.timestamp))
    .slice(0, 30);
  $("events").innerHTML = events.length
    ? events.map((e) => `<div class="event-row"><span class="event-type" aria-hidden="true">${e.type === "feed" ? "◷" : e.type === "schedule" ? "☷" : "•"}</span>
        <span>${esc(e.message)}</span><time>${esc(formatDate(e.timestamp))}</time></div>`).join("")
    : '<p class="muted">No activity in this category yet.</p>';
}

function renderDevices() {
  const ids = Object.keys(devices);
  $("device-select").hidden = !ids.length || mode === "mock";
  $("add-device").hidden = !user;
  $("device-select").innerHTML = ids.map((id) => `<option value="${esc(id)}">${esc(devices[id].name || id)}</option>`).join("");
  if (deviceId) $("device-select").value = deviceId;
  $("device-name").textContent = mode === "mock" ? "Proto (mock)" : devices[deviceId]?.name || "—";
  $("unlink-device").hidden = mode !== "live";
}

function setNotice() {
  const name = devices[deviceId]?.name || "Your device";
  $("mode-notice").textContent =
    mode === "mock"
      ? "Proto mock · Sample data only. Nothing is sent to Firebase."
      : !connected
        ? "No connection · This page can't reach Firebase. Showing the last data received. Schedule changes are disabled."
        : stale()
          ? `Device offline · ${name} hasn't reported for over 10 seconds. Showing its last readings. Schedule changes are saved and apply when it reconnects.`
          : `Device online · Syncing with ${name}.`;
}

function setBusy(value) {
  pending = value;
  document.querySelectorAll("#schedule-form button, #schedule-list button").forEach((b) => (b.disabled = value || !reachable()));
}

/* ---------- Schedules ---------- */

async function saveSchedule(id, value) {
  if (pending) return false;
  if (!reachable()) {
    toast("Connect to Firebase before saving changes.");
    return false;
  }
  setBusy(true);
  try {
    if (mode === "mock") {
      if (value === null) delete state.schedules[id];
      else state.schedules[id] = value;
      try { localStorage.setItem(MOCK_KEY, JSON.stringify(state.schedules)); } catch { /* optional */ }
      toast("Saved in this browser only (Proto mock).");
    } else {
      await api.set(api.ref(db, base() + "schedules/" + id), value);
      toast("Schedule saved.");
    }
    return true;
  } catch (error) {
    toast("Could not save schedule: " + error.message);
    return false;
  } finally {
    setBusy(false);
    render();
  }
}

function resetForm() {
  $("schedule-form").reset();
  $("schedule-time").value = phTime().input;
  $("schedule-id").value = "";
  $("save-schedule").textContent = "Add feeding time";
  $("cancel-edit").hidden = true;
}

$("schedule-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const raw = $("schedule-time").value;
  if (!/^([01][0-9]|2[0-3]):[0-5][0-9]$/.test(raw)) return;
  const [h, m] = raw.split(":").map(Number);
  const time = `${String(h % 12 || 12).padStart(2, "0")}:${String(m).padStart(2, "0")} ${h >= 12 ? "PM" : "AM"}`;
  const editing = $("schedule-id").value;
  if (Object.entries(state.schedules).some(([id, s]) => id !== editing && minutes(s.time) === minutes(time)))
    return toast("A feeding time already exists at " + time + ".");
  const id = editing || (mode === "mock" ? crypto.randomUUID() : api.push(api.ref(db, base() + "schedules")).key);
  const enabled = editing ? state.schedules[editing]?.enabled === true : true;
  if (await saveSchedule(id, { time, enabled, source: "dashboard" })) resetForm();
});

$("cancel-edit").addEventListener("click", resetForm);

$("schedule-list").addEventListener("click", async (event) => {
  const button = event.target.closest("button[data-action]");
  if (!button) return;
  const { action, id } = button.dataset;
  const item = state.schedules[id];
  if (!item) return;
  if (action === "edit") {
    const v = minutes(item.time);
    if (v > 1439) return toast("This schedule has an invalid time.");
    $("schedule-id").value = id;
    $("schedule-time").value = String(Math.floor(v / 60)).padStart(2, "0") + ":" + String(v % 60).padStart(2, "0");
    $("save-schedule").textContent = "Save changes";
    $("cancel-edit").hidden = false;
    $("schedule-time").focus();
  } else if (action === "toggle") {
    await saveSchedule(id, { ...item, enabled: item.enabled !== true });
  } else if (action === "delete" && confirm(`Delete the ${item.time} feeding time?`)) {
    if (await saveSchedule(id, null)) resetForm();
  }
});

/* ---------- Devices ---------- */

function unwatchDevice() {
  deviceUnsubs.forEach((u) => u());
  deviceUnsubs = [];
}

function watchDevice(id) {
  unwatchDevice();
  deviceId = id;
  mode = "live";
  state = empty();
  try { localStorage.setItem("aquasense.device." + user.uid, id); } catch { /* optional */ }
  for (const path of ["sensorData", "alerts", "schedules", "hardwareStatus"])
    deviceUnsubs.push(api.onValue(api.ref(db, base() + path), (s) => {
      const v = s.val() || {};
      // Ignore a momentary update that lacks the timestamp; keep the last known one.
      if (path === "sensorData" && v.lastUpdated === undefined && state.sensorData.lastUpdated !== undefined) v.lastUpdated = state.sensorData.lastUpdated;
      state[path] = v;
      render();
    }, (e) => toast(`${path}: ${e.message}`)));
  deviceUnsubs.push(
    api.onValue(
      api.query(api.ref(db, base() + "events"), api.orderByChild("timestamp"), api.limitToLast(30)),
      (s) => { state.events = s.val() || {}; render(); },
      (e) => toast("Events: " + e.message),
    ),
  );
  resetForm();
  show("dash");
  setNotice();
  renderDevices();
  render();
}

function startMock() {
  unwatchDevice();
  mode = "mock";
  deviceId = null;
  let saved = null;
  try { saved = JSON.parse(localStorage.getItem(MOCK_KEY)); } catch { /* optional */ }
  const valid = saved && typeof saved === "object" && Object.values(saved).every((s) => s && minutes(s.time) < 1440 && typeof s.enabled === "boolean");
  state = {
    sensorData: { ph: 7.2, temperature: 28.5, turbidity: 120, lastUpdated: Date.now() },
    alerts: {},
    hardwareStatus: { controller: "Online", feeder: "Working", rtc: "Online", wifi: "Connected", lcd: "Online", keypad: "Online" },
    schedules: valid ? saved : { m1: { time: "08:00 AM", enabled: true, source: "dashboard" }, m2: { time: "05:00 PM", enabled: true, source: "keypad" } },
    events: { m: { type: "system", message: "Proto mock connected", timestamp: Date.now() } },
  };
  resetForm();
  show("dash");
  setNotice();
  renderDevices();
  render();
}

$("pair-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const code = $("pair-code").value.trim().toUpperCase();
  if (!/^[A-Z0-9]{6}$/.test(code)) return toast("Enter the 6-character code shown on your device.");
  try {
    const id = (await api.get(api.ref(db, "pairingCodes/" + code))).val()?.deviceId;
    if (!id) return toast("Code not found. Check your device display and try again.");
    selectAfter = id;
    await api.update(api.ref(db), {
      [`devices/${id}/owner`]: user.uid,
      [`users/${user.uid}/devices/${id}`]: {
        name: $("pair-name").value.trim() || "Tank " + (Object.keys(devices).length + 1),
        pairedAt: api.serverTimestamp(),
      },
    });
    $("pair-form").reset();
    toast("Device paired.");
  } catch (error) {
    selectAfter = null;
    toast("Pairing failed: " + error.message);
  }
});

$("unlink-device").addEventListener("click", async () => {
  if (!deviceId || !confirm(`Unlink ${devices[deviceId]?.name || "this device"} from your account?`)) return;
  try {
    await api.update(api.ref(db), { [`users/${user.uid}/devices/${deviceId}`]: null, [`devices/${deviceId}/owner`]: null });
    toast("Device unlinked.");
  } catch (error) {
    toast("Could not unlink: " + error.message);
  }
});

$("device-select").addEventListener("change", (e) => watchDevice(e.target.value));
$("add-device").addEventListener("click", () => show("pair"));
$("pair-back").addEventListener("click", () => (mode === "mock" ? show("dash") : deviceId ? show("dash") : null));
$("connect-proto").addEventListener("click", startMock);
$("event-filter").addEventListener("change", (e) => { filter = e.target.value; render(); });

/* ---------- Account ---------- */

const AUTH_ERRORS = {
  "auth/invalid-credential": "Incorrect email or password.",
  "auth/email-already-in-use": "An account already uses this email address.",
  "auth/invalid-email": "Enter a valid email address.",
  "auth/weak-password": "Use a password with at least six characters.",
  "auth/operation-not-allowed": "Turn on Email/Password in Firebase Authentication first.",
};

async function authenticate(kind) {
  if (!auth) return ($("auth-message").textContent = "Firebase is still loading. Try again in a moment.");
  const buttons = [$("sign-in"), $("create-account")];
  buttons.forEach((b) => (b.disabled = true));
  $("auth-message").textContent = kind === "create" ? "Creating account…" : "Signing in…";
  try {
    const fn = kind === "create" ? authApi.createUserWithEmailAndPassword : authApi.signInWithEmailAndPassword;
    await fn(auth, $("auth-email").value.trim(), $("auth-password").value);
    $("auth-password").value = "";
  } catch (error) {
    $("auth-message").textContent = AUTH_ERRORS[error.code] || "Authentication failed. Try again.";
  } finally {
    buttons.forEach((b) => (b.disabled = false));
  }
}

$("auth-form").addEventListener("submit", (e) => { e.preventDefault(); authenticate("sign-in"); });
$("create-account").addEventListener("click", () => authenticate("create"));
$("sign-out").addEventListener("click", async () => {
  try { await authApi.signOut(auth); } catch { toast("Could not sign out. Try again."); }
});

function onUser(u) {
  user = u;
  unwatchDevice();
  userUnsubs.forEach((f) => f());
  userUnsubs = [];
  mode = "none";
  deviceId = null;
  devices = {};
  connected = false;
  state = empty();
  $("sign-out").hidden = !u;
  $("auth-status").textContent = u ? u.email : "Signed out";
  renderDevices();
  if (!u) {
    show("auth");
    $("auth-message").textContent = "Sign in with your dashboard account.";
    return render();
  }
  userUnsubs.push(api.onValue(api.ref(db, ".info/serverTimeOffset"), (s) => { serverOffset = s.val() || 0; }));
  userUnsubs.push(api.onValue(api.ref(db, ".info/connected"), (s) => { connected = s.val() === true; if (mode !== "none") setNotice(); render(); }));
  userUnsubs.push(
    api.onValue(
      api.ref(db, `users/${u.uid}/devices`),
      (s) => {
        devices = s.val() || {};
        if (mode === "mock") return renderDevices();
        let last = null;
        try { last = localStorage.getItem("aquasense.device." + u.uid); } catch { /* optional */ }
        const next = [selectAfter, deviceId, last].find((id) => id && devices[id]) || Object.keys(devices)[0];
        selectAfter = null;
        if (!next) {
          unwatchDevice();
          mode = "none";
          deviceId = null;
          state = empty();
          show("pair");
          renderDevices();
          render();
        } else if (next !== deviceId || mode !== "live") watchDevice(next);
        else { setNotice(); renderDevices(); }
      },
      (e) => toast("Devices: " + e.message),
    ),
  );
}

async function start() {
  show("auth");
  $("auth-status").textContent = "Sign in required";
  $("auth-message").textContent = "Connecting to Firebase…";
  try {
    if (["apiKey", "authDomain", "databaseURL", "projectId", "appId"].some((k) => !firebaseConfig[k]))
      throw new Error("Fill in firebase-config.js with your Firebase web app configuration.");
    const url = "https://www.gstatic.com/firebasejs/12.0.0/";
    const [appApi, a, d] = await Promise.all([import(url + "firebase-app.js"), import(url + "firebase-auth.js"), import(url + "firebase-database.js")]);
    api = d;
    authApi = a;
    const app = appApi.initializeApp(firebaseConfig);
    auth = authApi.getAuth(app);
    db = api.getDatabase(app);
    $("auth-message").textContent = "Sign in with your dashboard account.";
    authApi.onAuthStateChanged(auth, onUser);
  } catch (error) {
    $("auth-status").textContent = "Connection failed";
    $("auth-message").textContent = "Firebase setup error: " + error.message;
  }
}

/* ---------- Clock ---------- */

function tick() {
  if (mode === "mock") state.sensorData.lastUpdated = Date.now();
  render();
}

let wasStale = null;
setInterval(() => {
  $("clock").textContent = formatDate(Date.now());
  if (mode === "mock") state.sensorData.lastUpdated = Date.now();
  const st = stale();
  if (st !== wasStale) { wasStale = st; render(); } else renderSummary();
}, 1000);
setInterval(tick, 15000);
document.addEventListener("visibilitychange", () => { if (!document.hidden) tick(); });

resetForm();
tick();
start();
