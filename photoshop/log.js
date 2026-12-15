const LEVEL_KEY = "sudoLiquidGlass.logLevel";
const LEVELS = ["error", "warn", "info", "debug"];
const MAX_BYTES = 1024 * 1024;
const MAX_PENDING = 128;

function optional(read, fallback) {
  try {
    return read() || fallback;
  } catch (e) {
    return fallback;
  }
}

const uxp = optional(() => require("uxp"), {});
const files = uxp.storage && uxp.storage.localFileSystem;
const version = optional(() => JSON.parse(require("fs").readFileSync("plugin:/manifest.json", { encoding: "utf-8" })).version, "unknown");
const psVersion = optional(() => uxp.host.version, "unknown");
const platform = optional(() => require("os").platform(), "unknown");
const release = optional(() => require("os").release(), "");
const crumbs = new Array(64);
let nextCrumb = 0, crumbCount = 0;
const reported = new WeakSet();
let pending = [], reports = [], flushing, folder, reportSequence = 0, stepsDirty = false, sessionChecked = false;

function describe(value) {
  if (value && typeof value.message === "string") return value.message;
  if (value && typeof value.number === "number") return "Photoshop error " + value.number;
  if (value && typeof value.result === "number") return "Photoshop error " + value.result;
  return typeof value === "object" && value !== null ? "Unknown error object" : String(value);
}

function record(level, message, time = new Date().toISOString()) {
  const line = `${time} PS ${level} v${version} ${message.replace(/[\r\n\u2028\u2029]+/g, " ").slice(0, 2048)}`;
  if (!files || pending.length >= MAX_PENDING) console.log(line);
  else pending.push(line);
  return line;
}

function write(level, message) {
  const requested = LEVELS.indexOf(optional(() => localStorage.getItem(LEVEL_KEY), "info"));
  if (LEVELS.indexOf(level) <= (requested < 0 ? LEVELS.indexOf("info") : requested)) record(level, message);
}

function breadcrumb(message, level = "debug") {
  const time = new Date().toISOString();
  crumbs[nextCrumb] = `${time} ${message}`;
  nextCrumb = (nextCrumb + 1) % crumbs.length;
  crumbCount = Math.min(crumbCount + 1, crumbs.length);
  stepsDirty = true;
  write(level, message);
}

function error(context, cause) {
  if (cause && typeof cause === "object") {
    // The same exception can pass through the engine, a fallback, and the modal handler.
    if (reported.has(cause)) return;
    reported.add(cause);
  }
  const time = new Date().toISOString();
  const line = record("error", `${context}: ${describe(cause)}`, time);
  const steps = lastSteps();
  const stack = cause && cause.stack || new Error(context).stack || "(unavailable)";
  const body = [line, `Photoshop: ${psVersion}`, `Plugin: ${version}`, `OS: ${platform} ${release}`.trimEnd(),
    "", "Stack:", stack, "", "Breadcrumbs (oldest first):", ...steps, ""].join("\n");
  if (!files || reports.length >= MAX_PENDING) console.log(body);
  else {
    const stamp = time.replace(/[:.]/g, "-");
    const name = `err-${stamp}-${String(++reportSequence).padStart(8, "0")}.txt`;
    reports.push({ name, body });
  }
  flush();
}

function lastSteps() {
  return Array.from({ length: crumbCount }, (_, i) => crumbs[(nextCrumb - crumbCount + i + crumbs.length) % crumbs.length]);
}

// A native Photoshop crash kills the panel before any handler runs, so the last steps live on disk (steps.txt)
// and an open session marker left from last time is reported as a crash with those steps.
async function checkSession() {
  sessionChecked = true;
  const entries = await folder.getEntries();
  const marker = entries.find((entry) => entry.name === "session.open");
  if (marker) {
    const old = await marker.read();
    const stepsFile = entries.find((entry) => entry.name === "steps.txt");
    const steps = stepsFile ? await stepsFile.read() : "(none saved)";
    record("error", "previous session ended without closing the panel (Photoshop crashed, was killed, or quit with the panel open); started " + old);
    reports.push({ name: "err-" + new Date().toISOString().replace(/[:.]/g, "-") + "-previous-session.txt",
      body: ["Previous session ended unexpectedly. It started " + old + ".", "Photoshop now: " + psVersion, "Plugin: " + version,
        "", "Last steps before it ended (oldest first):", steps, ""].join("\n") });
  }
  await (await folder.createFile("session.open", { overwrite: true })).write(new Date().toISOString() + " Photoshop " + psVersion);
}

async function saveSteps() {
  stepsDirty = false;
  await (await folder.createFile("steps.txt", { overwrite: true })).write(lastSteps().join("\n") + "\n");
}

// Called when the panel closes normally, so the next start does not report a crash.
async function endSession() {
  await flush();
  try {
    const marker = folder && (await folder.getEntries()).find((entry) => entry.name === "session.open");
    if (marker) await marker.delete();
  } catch (e) { /* the next start will report a false crash; harmless */ }
}

function byteLength(text) {
  let size = 0;
  for (const char of text) {
    const code = char.charCodeAt(0);
    size += char.length === 2 ? 4 : code < 128 ? 1 : code < 2048 ? 2 : 3;
  }
  return size;
}

async function append(lines) {
  const chunk = lines.join("\n") + "\n";
  let file = (await folder.getEntries()).find((entry) => entry.name === "ps.log");
  if (file && (await file.getMetadata()).size + byteLength(chunk) > MAX_BYTES) {
    await folder.renameEntry(file, "ps.1.log", { overwrite: true });
    file = null;
  }
  if (!file) file = await folder.createFile("ps.log");
  await file.write(chunk, { append: true });
}

async function saveReports(batch) {
  const subfolder = (await folder.getEntries()).find((entry) => entry.name === "crashes") || await folder.createFolder("crashes");
  let entries = (await subfolder.getEntries()).filter((entry) => entry.isFile && /^err-.*\.txt$/.test(entry.name));
  entries.sort((a, b) => a.name.localeCompare(b.name));
  for (const { name, body } of batch) {
    while (entries.length >= 10) await entries.shift().delete();
    const file = await subfolder.createFile(name, { overwrite: true });
    await file.write(body);
    entries.push(file);
  }
}

function flush() {
  if (flushing || (!pending.length && !reports.length && !stepsDirty && sessionChecked)) return flushing;
  // One drain owns rotation and report retention; callers never wait for disk I/O.
  flushing = Promise.resolve().then(async () => {
    do {
      const lines = pending, batch = reports;
      pending = [];
      reports = [];
      try {
        if (!folder) folder = await files.getDataFolder();
        if (!sessionChecked) await checkSession();
        if (stepsDirty) await saveSteps();
      } catch (e) {
        lines.forEach((line) => console.log(line));
        batch.forEach(({ body }) => console.log(body));
        continue;
      }
      if (lines.length) {
        try {
          await append(lines);
        } catch (e) {
          lines.forEach((line) => console.log(line));
        }
      }
      if (batch.length) {
        try {
          await saveReports(batch);
        } catch (e) {
          batch.forEach(({ body }) => console.log(body));
        }
      }
    } while (pending.length || reports.length);
    flushing = null;
  });
  return flushing;
}

module.exports = { breadcrumb, describe, endSession, error, flush, version, write };
