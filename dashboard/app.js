
import { firebaseConfig, demoMode } from "./firebase-config.js";
import { dateOf, formatDate, phTime, nextFeeding } from "./time.js";

const $ = (id) => document.getElementById(id);
const state = {
  sensorData: {},
  alerts: {},
  schedules: {},
  events: {},
  hardwareStatus: {},
};
let scenario = "normal",
  eventFilter = "all",
  prototypeMode = "none";
let connected = false,
  authenticated = false,
  auth,
  authApi,
  db,
  api,
  pending = false;
let firebaseUnsubscribes = [];

const escapeHTML = (value) =>
  String(value ?? "").replace(
    /[&<>"']/g,
    (char) =>
      ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[
        char
      ],
  );

const stale = () => {
  const age = Date.now() - dateOf(state.sensorData.lastUpdated).getTime();
  return !Number.isFinite(age) || age > 60000 || age < -60000;
};

function toast(message) {
  $("toast").textContent = message;
  $("toast").hidden = false;
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => ($("toast").hidden = true), 6000);
}

function numeric(value) {
  return typeof value === "number" && Number.isFinite(value);
}

function status(key, value) {
  if (
    (prototypeMode !== "mock" && !demoMode && !connected) ||
    stale() ||
    !numeric(value)
  )
    return ["offline", "No fresh data"];

  if (key === "ph")
    return value < 6 || value > 9
      ? ["danger", "Outside range"]
      : value < 6.5 || value > 8.5
        ? ["warning", "Check reading"]
        : ["", "In range"];

  if (key === "temperature")
    return value < 22 || value > 32
      ? ["danger", "Outside range"]
      : value < 24 || value > 30
        ? ["warning", "Check reading"]
        : ["", "In range"];

  return ["", "Reference reading"];
}

function render() {
  renderSummary();
  renderComponents();

  $("connection-status").textContent = prototypeMode === "mock"
    ? "● Proto mock"
    : demoMode
    ? "● Demo mode"
    : connected && authenticated
      ? "● Firebase connected"
      : "○ Disconnected";

  $("updated").textContent =
    (stale() ? "Stale · " : "Updated · ") +
    formatDate(state.sensorData.lastUpdated);

  const metrics = [
    ["ph", "pH level", "", "6.5–8.5 reference", "◉", "pH sensor + module"],
    [
      "temperature",
      "Water temperature",
      "°C",
      "24–30 °C reference",
      "♧",
      "DS18B20 waterproof sensor",
    ],
    [
      "turbidity",
      "Turbidity",
      "NTU",
      "Requires calibration to NTU",
      "≋",
      "Turbidity sensor module",
    ],
  ];

  $("metrics").innerHTML = metrics
    .map(([key, label, unit, reference, icon, sensor]) => {
      const value = state.sensorData[key],
        [kind, message] = status(key, value);

      return (
        '<article class="metric"><div class="metric-top">' +
        label +
        '<span class="metric-icon">' +
        icon +
        '</span></div><div class="value">' +
        (numeric(value) ? value.toFixed(key === "turbidity" ? 0 : 1) : "—") +
        "<small>" +
        unit +
        '</small></div><div class="metric-foot"><span class="state ' +
        kind +
        '">' +
        message +
        "</span><span>" +
        reference +
        '</span></div><p class="sensor-source">' +
        sensor +
        "</p></article>"
      );
    })
    .join("");

  const entries = Object.entries(state.schedules).sort(
    (a, b) => minutes(a[1].time) - minutes(b[1].time),
  );

  $("schedule-list").innerHTML = entries.length
    ? entries
        .map(
          ([id, schedule]) =>
            '<div class="schedule-row ' +
            (schedule.enabled === true ? "" : "is-paused") +
            '"><strong>' +
            escapeHTML(schedule.time) +
            "</strong><small>Daily · PH (UTC+8) · " +
            escapeHTML(schedule.source || "device") +
            '</small><button class="secondary" data-action="toggle" data-id="' +
            escapeHTML(id) +
            '" aria-pressed="' +
            (schedule.enabled === true) +
            '">' +
            (schedule.enabled === true ? "Enabled" : "Paused") +
            '</button><button class="secondary" data-action="edit" data-id="' +
            escapeHTML(id) +
            '">Edit</button><button class="secondary" data-action="delete" data-id="' +
            escapeHTML(id) +
            '">Delete</button></div>',
        )
        .join("")
    : '<p class="muted">No feeding schedules yet. Add your first daily feeding time above.</p>';

  const alerts = Object.entries(state.alerts).filter(
    ([, value]) =>
      typeof value === "string" &&
      !["Normal", "Working", "Online", "Connected"].includes(value),
  );

  $("alerts").innerHTML =
    (!stale() && alerts.length === 0
      ? '<div class="alert good">No active alerts reported.</div>'
      : "") +
    (stale()
      ? '<div class="alert">Waiting for fresh sensor data. Displayed readings may be outdated.</div>'
      : "") +
    alerts
      .map(
        ([key, value]) =>
          '<div class="alert">' +
          escapeHTML(key.replace(/Status$/, "").replace(/([A-Z])/g, " $1")) +
          ": " +
          escapeHTML(value) +
          "</div>",
      )
      .join("");

  const events = Object.values(state.events)
    .filter((event) => eventFilter === "all" || event.type === eventFilter)
    .sort((a, b) => dateOf(b.timestamp) - dateOf(a.timestamp))
    .slice(0, 30);

  $("events").innerHTML = events.length
    ? events
        .map(
          (event) =>
            '<div class="event-row"><span class="event-type" aria-hidden="true">' +
            (event.type === "feed"
              ? "◷"
              : event.type === "schedule"
                ? "☷"
                : "•") +
            "</span><span>" +
            escapeHTML(event.message) +
            "</span><time>" +
            escapeHTML(formatDate(event.timestamp)) +
            "</time></div>",
        )
        .join("")
    : '<p class="muted">No activity in this category yet.</p>';

  setBusy(pending);
}

function renderComponents() {
  const unavailable =
    stale() || (prototypeMode !== "mock" && !demoMode && !connected);

  const hardware = [
    ["controller", "ESP32 Dev Board", "Main controller"],
    ["feeder", "Micro servo", "Feeder gate"],
    ["rtc", "DS3231 RTC", "Local feeding clock"],
    ["wifi", "ESP32 Wi-Fi", "Device network connection"],
    ["lcd", "16×2 LCD + I2C", "Local display"],
    ["keypad", "4×4 matrix keypad", "Local schedule and feeding input"],
  ];

  $("hardware-list").innerHTML = hardware
    .map(([key, label, purpose]) => {
      const reported = state.hardwareStatus[key];
      const known = typeof reported === "string" && reported.trim().length > 0;

      const value = unavailable
        ? "No fresh report"
        : known
          ? reported
          : "Not reported";

      const good = ["Online", "Connected", "Working", "Idle"].includes(value);
      const bad = ["Fault", "Danger"].includes(value);

      const kind =
        unavailable || !known
          ? "offline"
          : bad
            ? "danger"
            : good
              ? ""
              : "warning";

      return (
        '<article class="hardware-item"><div><strong>' +
        label +
        "</strong><small>" +
        purpose +
        '</small></div><span class="state ' +
        kind +
        '">' +
        escapeHTML(value) +
        "</span></article>"
      );
    })
    .join("");
}

function minutes(time) {
  const match = /^(0?[1-9]|1[0-2]):([0-5][0-9]) (AM|PM)$/.exec(time || "");

  return match
    ? ((Number(match[1]) % 12) + (match[3] === "PM" ? 12 : 0)) * 60 +
        Number(match[2])
    : 1440;
}

function setBusy(value) {
  pending = value;

  document
    .querySelectorAll("#schedule-form button, #schedule-list button")
    .forEach(
      (button) =>
        (button.disabled =
          value ||
          (!demoMode &&
            prototypeMode !== "mock" &&
            (!connected || !authenticated))),
    );
}

async function changeSchedule(id, value) {
  if (pending) return false;

  if (
    !demoMode &&
    prototypeMode !== "mock" &&
    (!connected || !authenticated)
  ) {
    toast("Connect to Firebase before saving changes.");
    return false;
  }

  setBusy(true);

  try {
    if (demoMode || prototypeMode === "mock") {
      if (value === null) delete state.schedules[id];
      else state.schedules[id] = value;

      saveDemoSchedules();

      addDemoEvent(
        "schedule",
        value === null
          ? "Feeding schedule removed"
          : "Feeding schedule saved · " + value.time,
      );

      toast(
        prototypeMode === "mock"
          ? "Proto schedule saved in this browser."
          : "Demo schedule saved in this browser.",
      );
    } else {
      await api.set(api.ref(db, "schedules/" + id), value);
      toast("Schedule saved to Firebase.");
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

$("schedule-form").addEventListener("submit", async (event) => {
  event.preventDefault();

  const raw = $("schedule-time").value;
  if (!/^([01][0-9]|2[0-3]):[0-5][0-9]$/.test(raw)) return;

  const [hour, minute] = raw.split(":").map(Number);

  const time =
    String(hour % 12 || 12).padStart(2, "0") +
    ":" +
    String(minute).padStart(2, "0") +
    (hour >= 12 ? " PM" : " AM");

  const editing = $("schedule-id").value;

  if (
    Object.entries(state.schedules).some(
      ([id, item]) => id !== editing && minutes(item.time) === minutes(time),
    )
  ) {
    toast("A schedule already exists at that time.");
    return;
  }

  const id =
    editing ||
    (demoMode || prototypeMode === "mock"
      ? crypto.randomUUID()
      : api.push(api.ref(db, "schedules")).key);

  if (
    await changeSchedule(id, {
      time,
      enabled: editing ? state.schedules[editing]?.enabled === true : true,
      source: "dashboard",
    })
  )
    resetForm();
});

function resetForm() {
  $("schedule-form").reset();
  $("schedule-time").value = phTime().input;
  $("schedule-id").value = "";
  $("save-schedule").textContent = "+ Add schedule";
  $("cancel-edit").hidden = true;
}

$("cancel-edit").addEventListener("click", resetForm);

$("schedule-list").addEventListener("click", async (event) => {
  const button = event.target.closest("button[data-action]");
  if (!button) return;

  const { action, id } = button.dataset,
    item = state.schedules[id];

  if (!item) return;

  if (action === "edit") {
    const value = minutes(item.time);

    if (value > 1439) {
      toast("This schedule has an invalid time.");
      return;
    }

    $("schedule-id").value = id;
    $("schedule-time").value =
      String(Math.floor(value / 60)).padStart(2, "0") +
      ":" +
      String(value % 60).padStart(2, "0");

    $("save-schedule").textContent = "Save changes";
    $("cancel-edit").hidden = false;
    $("schedule-time").focus();
  } else if (action === "toggle") {
    await changeSchedule(id, { ...item, enabled: item.enabled !== true });
  } else if (
    action === "delete" &&
    confirm("Delete the " + item.time + " feeding schedule?")
  ) {
    if (await changeSchedule(id, null)) resetForm();
  }
});

async function start() {
  if (demoMode) {
    $("auth-gate").hidden = true;
    $("prototype-setup").hidden = true;
    $("overview").hidden = false;
    prototypeMode = "mock";
    state.schedules = loadDemoSchedules();
    applyScenario("normal");

    $("mode-notice").textContent =
      "Demo mode · Readings and activity are simulated. Schedules are saved only in this browser and do not control a device.";

    render();
    return;
  }

  $("demo-controls").hidden = true;
  $("auth-gate").hidden = false;
  $("overview").hidden = true;
  $("auth-status").textContent = "Sign in required";
  $("auth-message").textContent = "Connecting to your Firebase project…";

  try {
    if (
      ["apiKey", "authDomain", "databaseURL", "projectId", "appId"].some(
        (key) => !firebaseConfig[key],
      )
    )
      throw new Error(
        "Fill in firebase-config.js with your Firebase web app configuration.",
      );

    const base = "https://www.gstatic.com/firebasejs/12.0.0/";

    const [appApi, firebaseAuthApi, databaseApi] = await Promise.all([
      import(base + "firebase-app.js"),
      import(base + "firebase-auth.js"),
      import(base + "firebase-database.js"),
    ]);

    api = databaseApi;
    authApi = firebaseAuthApi;

    const app = appApi.initializeApp(firebaseConfig);
    auth = authApi.getAuth(app);
    db = api.getDatabase(app);

    authApi.onAuthStateChanged(auth, (user) => {
      authenticated = Boolean(user);
      $("auth-gate").hidden = Boolean(user);
      $("sign-out").hidden = !user;
      $("auth-status").textContent = user ? user.email : "Signed out";

      if (user) {
        prototypeMode = "none";
        $("overview").hidden = true;
        $("prototype-setup").hidden = false;
        attachDatabaseListeners();
      } else {
        detachDatabaseListeners();
        prototypeMode = "none";
        $("overview").hidden = true;
        $("prototype-setup").hidden = true;
        $("auth-message").textContent = "Sign in with your dashboard account.";
      }

      render();
    });

    $("auth-message").textContent = "Sign in with your dashboard account.";
  } catch (error) {
    $("auth-status").textContent = "Connection failed";
    $("auth-message").textContent = "Firebase setup error · " + error.message;
  }
}

function detachDatabaseListeners() {
  firebaseUnsubscribes.forEach((unsubscribe) => unsubscribe());
  firebaseUnsubscribes = [];
  connected = false;
}

function attachDatabaseListeners() {
  if (firebaseUnsubscribes.length) return;

  firebaseUnsubscribes.push(
    api.onValue(api.ref(db, ".info/connected"), (snapshot) => {
      connected = snapshot.val() === true;
      if (prototypeMode !== "mock") {
        $("mode-notice").textContent = connected
          ? "Live Firebase mode · Sensor data and schedules are syncing."
          : "Disconnected · Showing the last received data. Schedule changes are disabled.";
      }
      render();
    }),
  );

  ["sensorData", "alerts", "schedules", "hardwareStatus"].forEach((path) => {
    firebaseUnsubscribes.push(
      api.onValue(
        api.ref(db, path),
        (snapshot) => {
          if (prototypeMode === "mock" && !snapshot.exists()) return;
          state[path] = snapshot.val() || {};
          if (path === "sensorData" && snapshot.exists()) activateLivePrototype();
          render();
        },
        (error) => toast(path + ": " + error.message),
      ),
    );
  });

  firebaseUnsubscribes.push(
    api.onValue(
      api.query(
        api.ref(db, "events"),
        api.orderByChild("timestamp"),
        api.limitToLast(30),
      ),
      (snapshot) => {
        if (prototypeMode === "mock" && !snapshot.exists()) return;
        state.events = snapshot.val() || {};
        render();
      },
      (error) => toast("Events: " + error.message),
    ),
  );
}

function activateLivePrototype() {
  prototypeMode = "live";
  $("prototype-setup").hidden = true;
  $("overview").hidden = false;
  $("mode-notice").textContent =
    "Live Firebase mode · Sensor data and schedules are syncing.";
}

function activateMockPrototype() {
  prototypeMode = "mock";
  state.sensorData = {
    ph: 7.2,
    temperature: 28.5,
    turbidity: 120,
    phSolutionLevel: 60,
    turbiditySolutionLevel: 55,
    lastUpdated: Date.now(),
  };
  state.alerts = {};
  state.hardwareStatus = {
    controller: "Online",
    feeder: "Working",
    rtc: "Online",
    wifi: "Connected",
    lcd: "Online",
    keypad: "Online",
  };
  state.schedules = loadDemoSchedules();
  state.events = {
    proto: {
      type: "system",
      message: "Proto mock prototype connected",
      timestamp: Date.now(),
    },
  };
  $("prototype-setup").hidden = true;
  $("overview").hidden = false;
  $("mode-notice").textContent =
    "Proto mock prototype · Displaying local sample data. No data is being sent to Firebase.";
  render();
}

function authErrorMessage(error) {
  const messages = {
    "auth/invalid-credential": "Incorrect email or password.",
    "auth/email-already-in-use": "An account already uses this email address.",
    "auth/invalid-email": "Enter a valid email address.",
    "auth/weak-password": "Use a password with at least six characters.",
    "auth/operation-not-allowed": "Enable Email/Password in Firebase Authentication first.",
  };
  return messages[error.code] || "Authentication failed. Please try again.";
}

async function authenticate(mode) {
  if (!auth || !authApi) {
    $("auth-message").textContent = "Firebase is still loading. Please try again shortly.";
    return;
  }

  const email = $("auth-email").value.trim();
  const password = $("auth-password").value;
  const buttons = [$("sign-in"), $("create-account")];

  buttons.forEach((button) => (button.disabled = true));
  $("auth-message").textContent = mode === "create" ? "Creating account…" : "Signing in…";

  try {
    if (mode === "create") {
      await authApi.createUserWithEmailAndPassword(auth, email, password);
    } else {
      await authApi.signInWithEmailAndPassword(auth, email, password);
    }
    $("auth-password").value = "";
  } catch (error) {
    $("auth-message").textContent = authErrorMessage(error);
  } finally {
    buttons.forEach((button) => (button.disabled = false));
  }
}

$("auth-form").addEventListener("submit", (event) => {
  event.preventDefault();
  authenticate("sign-in");
});

$("create-account").addEventListener("click", () => authenticate("create"));

$("connect-proto").addEventListener("click", activateMockPrototype);

$("sign-out").addEventListener("click", async () => {
  if (!auth || !authApi) return;
  try {
    await authApi.signOut(auth);
  } catch {
    toast("Could not sign out. Please try again.");
  }
});

function updateTime() {
  $("clock").textContent = formatDate(Date.now());
  renderSummary();
}

function tick() {
  if ((demoMode || prototypeMode === "mock") && scenario !== "offline")
    state.sensorData.lastUpdated = Date.now();

  render();
}

function renderSummary() {
  const active = Object.values(state.schedules).filter(
    (item) => item.enabled === true && minutes(item.time) < 1440,
  );

  const next = nextFeeding(active, minutes);

  $("next-feed").textContent = next ? next.time : "No active schedule";

  $("next-feed-detail").textContent = next
    ? (next.tomorrow ? "Tomorrow" : "Today") +
      " · PH (UTC+8) · in " +
      Math.floor(next.wait / 3600) +
      "h " +
      Math.floor((next.wait % 3600) / 60) +
      "m " +
      (next.wait % 60) +
      "s"
    : "Add or enable a daily feeding time";

  $("schedule-count").textContent =
    active.length + " active " + (active.length === 1 ? "time" : "times");

  const warnings = Object.values(state.alerts).some(
    (value) => !["Normal", "Working", "Online", "Connected"].includes(value),
  );

  const abnormal = ["ph", "temperature"].some((key) =>
    ["danger", "warning"].includes(status(key, state.sensorData[key])[0]),
  );

  const unavailable =
    stale() || (prototypeMode !== "mock" && !demoMode && !connected);

  $("tank-condition").textContent = unavailable
    ? "Awaiting fresh data"
    : warnings || abnormal
      ? "Needs attention"
      : "Readings in range";

  $("tank-description").textContent = unavailable
    ? "Check the last reported update"
    : warnings || abnormal
      ? "Review the alerts below"
      : "pH and temperature reference ranges";
}

const demoStorageKey = "aquasense.demo.schedules.v1";

function loadDemoSchedules() {
  try {
    const saved = JSON.parse(localStorage.getItem(demoStorageKey));

    if (
      saved &&
      typeof saved === "object" &&
      !Array.isArray(saved) &&
      Object.entries(saved).every(
        ([id, item]) =>
          /^[A-Za-z0-9_-]+$/.test(id) &&
          item &&
          minutes(item.time) < 1440 &&
          typeof item.enabled === "boolean",
      )
    )
      return saved;
  } catch {
    /* Storage is optional in private browsing. */
  }

  return {
    demo1: { time: "08:00 AM", enabled: true, source: "dashboard" },
    demo2: { time: "05:00 PM", enabled: true, source: "keypad" },
  };
}

function saveDemoSchedules() {
  try {
    localStorage.setItem(demoStorageKey, JSON.stringify(state.schedules));
  } catch {
    toast("Browser storage unavailable. Changes will last until reload.");
  }
}

function addDemoEvent(type, message) {
  state.events[crypto.randomUUID()] = {
    type,
    message,
    timestamp: Date.now(),
  };

  const ids = Object.keys(state.events);
  if (ids.length > 30) delete state.events[ids[0]];
}

function applyScenario(value) {
  scenario = value;

  state.sensorData = {
    ph: value === "warning" ? 6.2 : 7.2,
    temperature: value === "warning" ? 31.4 : 28.5,
    turbidity: value === "warning" ? 185 : 120,
    phSolutionLevel: 60,
    turbiditySolutionLevel: 55,
    lastUpdated: Date.now() - (value === "offline" ? 120000 : 0),
  };

  state.hardwareStatus = {
    controller: "Online",
    feeder: value === "warning" ? "Fault" : "Working",
    rtc: "Online",
    wifi: "Connected",
    lcd: "Online",
    keypad: "Online",
  };

  state.alerts =
    value === "warning"
      ? {
          phStatus: "Warning",
          temperatureStatus: "Warning",
          hardwareStatus: "Fault · Feeder servo needs inspection",
        }
      : value === "offline"
        ? { hardwareStatus: "Offline · No recent device update" }
        : {};

  addDemoEvent(
    "system",
    "Demo scenario · " +
      {
        normal: "Normal conditions",
        warning: "Needs attention",
        offline: "Device offline",
      }[value],
  );

  render();
}

$("demo-scenario").addEventListener("change", (event) => {
  if (demoMode) applyScenario(event.target.value);
});

$("reset-demo").addEventListener("click", () => {
  if (
    !demoMode ||
    !confirm("Reset demo schedules and activity to their original samples?")
  )
    return;

  try {
    localStorage.removeItem(demoStorageKey);
  } catch {}

  state.schedules = loadDemoSchedules();
  state.events = {};
  $("demo-scenario").value = "normal";

  applyScenario("normal");
  resetForm();

  toast("Demo reset to the original sample data.");
});

$("event-filter").addEventListener("change", (event) => {
  eventFilter = event.target.value;
  render();
});

resetForm();
tick();
updateTime();

setInterval(updateTime, 1000);
setInterval(tick, 15000);

document.addEventListener("visibilitychange", () => {
  if (!document.hidden) {
    tick();
    updateTime();
  }
});

start();
