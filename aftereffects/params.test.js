// The After Effects / Premiere table must offer what the Photoshop panel offers: same defaults, looks, labels and ranges.
const fs = require("fs");
const path = require("path");
const assert = require("assert");
const { createHash } = require("node:crypto");
const { DEFAULTS, LOOKS } = require("../photoshop/looks.js");

const header = fs.readFileSync(path.join(__dirname, "Source/GlassHost.h"), "utf8");
const panel = fs.readFileSync(path.join(__dirname, "../photoshop/index.js"), "utf8");
const num = (s) => parseFloat(s);

// Defaults
const defaults = header.match(/kDefaults\[kCoreCount\] = \{([^}]+)\}/)[1].split(",").map(num);
assert.deepStrictEqual(defaults, DEFAULTS, "kDefaults differs from looks.js");
for (const file of ["Source/LiquidGlassPlugin.cpp", "test/dialog_test.cpp"]) {
  const cpp = fs.readFileSync(path.join(__dirname, "../illustrator", file), "utf8");
  const values = cpp.match(/kDefaults\[kParamCount\] = \{([^}]+)\}/)[1].split(",").map(num);
  assert.deepStrictEqual(values, DEFAULTS, `Illustrator ${file} defaults differ from looks.js`);
}

// Looks, name by name, every value
const looks = [...header.matchAll(/\{ "([^"]+)", \{((?:\s*\{\d+, [-\d.]+f?\},?)*)\s*\} \}/g)].map((m) => {
  const values = DEFAULTS.slice();
  for (const v of m[2].matchAll(/\{(\d+), ([-\d.]+)f?\}/g)) values[+v[1]] = num(v[2]);
  return { name: m[1], values };
});
assert.deepStrictEqual(looks.map((l) => l.name), LOOKS.map((l) => l.name), "look names differ");
looks.forEach((l, i) => assert.deepStrictEqual(l.values, LOOKS[i].values, `look ${l.name} differs`));
assert.ok(header.includes(`"Choose a look...|${LOOKS.map((l) => l.name).join("|")}"`), "Look popup items differ");

// Slider rows: [index, "Label", min, max, ...] in the panel, K_FLOAT rows here. Frost and Lens etc. appear once each.
const sliders = [...panel.matchAll(/\[(\d+), "([^"]+)", (-?[\d.]+), (-?[\d.]+), [\d.]+, "/g)].map((m) => ({ core: +m[1], label: m[2], min: num(m[3]), max: num(m[4]) }));
const rows = new Map([...header.matchAll(/K_FLOAT, (\d+), "([^"]+)", (-?[\d.]+)f?, (-?[\d.]+)f?, (-?[\d.]+)f?,/g)].map((m) => [+m[1], { label: m[2], min: num(m[3]), max: num(m[4]), dflt: num(m[5]) }]));
assert.ok(sliders.length >= 25, "panel sliders not found");
for (const s of sliders) {
  const r = rows.get(s.core);
  if (header.includes(`K_ANGLE, ${s.core}, "${s.label}"`)) continue; // an angle dial covers the panel's -180..180 slider
  assert.ok(r, `no row for param ${s.core} (${s.label})`);
  assert.deepStrictEqual({ label: r.label, min: r.min, max: r.max }, { label: s.label, min: s.min, max: s.max }, `param ${s.core}`);
  const hostDefaults = { 3: 30, 13: 0.25 }; // this host starts with a stronger edge and a shadow; looks stay the same
  assert.strictEqual(r.dflt, hostDefaults[s.core] ?? DEFAULTS[s.core], `default of param ${s.core}`);
}

// Every one of the 42 values has a control (sliders + dials + colours + popups).
const driven = new Set(rows.keys());
for (const m of header.matchAll(/K_(ANGLE|POPUP|COLOR), (\d+),/g)) {
  driven.add(+m[2]);
  if (m[1] === "COLOR") [1, 2].forEach((d) => driven.add(+m[2] + d));
}
assert.strictEqual(driven.size, DEFAULTS.length, "a param has no control");

// Saved IDs stay append-only; the Lens checkbox moves later runtime indices by exactly one.
const ids = header.match(/enum ParamId \{([\s\S]*?)\};/)[1].match(/P_\w+/g);
assert.strictEqual(ids.indexOf("P_E_ANIM") + 1, 80);
assert.strictEqual(ids.indexOf("P_LIQUID_LETTERS") + 1, 81);
const luma = ["P_T_LUMA", "P_THRESHOLD", "P_MASK_SOFTNESS", "P_INVERT", "P_E_LUMA"];
const liquid = ["P_T_LIQUID", "P_LIQUID", "P_LIQ_AMOUNT", "P_VISCOSITY", "P_TENSION", "P_STRETCH", "P_TAIL", "P_RIPPLES", "P_E_LIQUID"];
const apple = ["P_T_APPLE", "P_GLARE", "P_GLARE_FOCUS", "P_GLARE_SIZE", "P_FRESNEL", "P_SHARP_RIM", "P_DOME", "P_E_APPLE"];
const group = ["P_T_GROUP", "P_SLOT2", "P_SLOT3", "P_SLOT4", "P_SLOT5", "P_SLOT6", "P_SLOT7", "P_SLOT8", "P_E_GROUP"];
const extra = ["P_T_EXTRA", "P_IRID", "P_IRID_SIZE", "P_LIGHT_COLOR", "P_LIGHT2_COLOR", "P_BACKLIGHT", "P_FLUTES", "P_FLUTE_WIDTH", "P_FLUTE_ANGLE", "P_THICKNESS", "P_THICK_ANGLE", "P_E_EXTRA"];
const overrideRows = Array.from({ length: 8 }, (_, i) => {
  const slot = i + 1, id = `P_OV${slot}`;
  return [
    [`P_T_OV${slot}`, "K_TOPIC_CLOSED", `"Override: ${i === 0 ? "Shape from layer" : `Layer ${slot}`}"`, 0, 0, 0, 0],
    [`${id}_ON`, "K_CHECK", '"Override"', 0, 1, 0, 0],
    [`${id}_BULGE`, "K_FLOAT", '"Bulge"', 0, 1, 0, 2],
    [`${id}_LENS`, "K_FLOAT", '"Lens"', 0, 200, 80, 0],
    [`${id}_FROST`, "K_FLOAT", '"Frost"', 0, 200, 3, 0],
    [`${id}_TINT`, "K_COLOR", '"Tint colour"', 0, 0, 0, 0],
    [`${id}_TINT_AMT`, "K_FLOAT", '"Tint amount"', 0, 1, 0, 2],
    [`P_E_OV${slot}`, "K_END", "nullptr", 0, 0, 0, 0],
  ];
}).flat();
const tail = [...liquid, ...apple, ...group, ...extra, ...overrideRows.map(([id]) => id)]; // appended groups, last in both effects
assert.deepStrictEqual(ids.slice(81), [...luma, ...tail, "P_LAYER_COUNT"]);
const table = header.match(/const Row kRows\[\] = \{([\s\S]*?)\n\};/)[1];
// Frozen from the shipping table before W1: numeric ID definitions, stream order, and registered names.
const savedIdDefinitions = header.match(/enum ParamId \{([\s\S]*?)\};/)[1].replace(/\/\/[^\n]*|\s+/g, "").replace(/P_LAYER_COUNT,$/, "");
const savedStreams = [...table.matchAll(/\{ (P_\w+), K_\w+, -?\d+, ("[^"]+"|nullptr),/g)]
  .filter(([, id]) => id !== "P_LAYER_COUNT")
  .map(([, id, label]) => `${id}=${label}`).join("\n");
assert.strictEqual(createHash("sha256").update(savedIdDefinitions + "\n" + savedStreams).digest("hex"),
  "bfdadce9dd09ad5af0bbfff0645b9310fd9a36ac3b1334f6e3d80d2c73330dc1",
  "saved parameter IDs, indices, or registered names changed");
assert.doesNotMatch(table, /, K_TOPIC,/);
const helpIds = require("./gen_help.js")();
assert.deepStrictEqual([...helpIds], [...table.matchAll(/\{ (P_\w+), (?!K_TOPIC|K_END)K_\w+,/g)].map(m => m[1]));
const mainTable = table.replace(/#ifdef LG_BRIGHTNESS[\s\S]*?#endif/g, "");
const rowIds = (text) => [...text.matchAll(/\{ (P_\w+), K_/g)].map((m) => m[1]);
const mainIds = rowIds(mainTable), brightnessIds = rowIds(table);
assert.strictEqual(mainIds.pop(), "P_LAYER_COUNT");
assert.strictEqual(brightnessIds.pop(), "P_LAYER_COUNT");
assert.deepStrictEqual(mainIds.filter((id) => id !== "P_LIQUID_LETTERS" && !tail.includes(id)), ids.slice(0, 80));
assert.deepStrictEqual(mainIds.slice(-tail.length), tail);
assert.strictEqual(mainIds.indexOf("P_LIQUID_LETTERS"), mainIds.indexOf("P_MERGE") + 1);
assert.deepStrictEqual(brightnessIds, [...mainIds.slice(0, -tail.length), ...luma, ...tail]);
assert.match(mainTable, /P_LIQUID_LETTERS, K_CHECK, -1, "Liquid letters", 0, 1, 0,/);
assert.match(table, /P_THRESHOLD, K_FLOAT, -1, "Threshold", 0, 1, 0.5f,/);
assert.match(table, /P_MASK_SOFTNESS, K_FLOAT, -1, "Softness", 0, 1, 1,/);
for (const [id, kind, label, min, max, dflt, prec] of overrideRows) {
  assert.ok(table.includes(`{ ${id}, ${kind}, -1, ${label}, ${min}, ${max}, ${dflt}, ${prec}, nullptr }`), `incorrect override row: ${id}`);
}

const names = fs.readFileSync(path.join(__dirname, "Source/LiquidGlassNames.h"), "utf8");
for (const name of ["Liquid Glass", "Liquid Glass (test)", "Liquid Glass Brightness", "Liquid Glass Brightness (test)"]) {
  assert.ok(names.includes(`LG_NAME "${name}"`), `missing identity: ${name}`);
}
assert.strictEqual(new Set([...names.matchAll(/#define LG_MATCH "([^"]+)"/g)].map((m) => m[1])).size, 4);

// Suites: every version must exist in After Effects 2026 (26.0). A newer one makes the host refuse it and the effect fails on apply
// with "not able to acquire AEFX suite" (GitHub issue #1: CompSuite13 is AE 26.3+). Raise a version only with a fallback.
const maxSuite = { Comp: 12, Stream: 6, Layer: 9, Item: 9, Effect: 5, Proj: 6, Utility: 6, Register: 5, Render: 5, DynamicStream: 4,
  World: 3, LayerRenderOptions: 2, Camera: 2, Collection: 2, PFInterface: 1, Memory: 1 };
const sources = fs.readdirSync(path.join(__dirname, "Source")).map((f) => fs.readFileSync(path.join(__dirname, "Source", f), "utf8")).join("\n");
assert.match(sources, /case K_TOPIC_CLOSED:\s+def\.flags = PF_ParamFlag_START_COLLAPSED;/);
const studioTopics = sources.match(/constexpr int kTopicOrder\[\] = \{([^}]+)\}/)[1].match(/P_T_\w+/g);
const nativeTopics = [...table.matchAll(/\{ (P_T_\w+), K_TOPIC_CLOSED,/g)].map(m => m[1]);
assert.deepStrictEqual(studioTopics.sort(), nativeTopics.sort(), "More and Help should list every native topic once");
for (const [, suite, v] of sources.matchAll(/kAEGP(\w+?)SuiteVersion(\d+)/g)) {
  assert.ok(suite in maxSuite, `AEGP ${suite} suite: add its AE 26.0 version to maxSuite`);
  assert.ok(+v <= maxSuite[suite], `AEGP ${suite} suite version ${v} is newer than After Effects 26.0 has (max ${maxSuite[suite]})`);
}

// The conversion script baked into the plug-in (GlassConvert.h) must parse, take exactly its arguments, and contain no other
// % (it goes through snprintf).
const convert = fs.readFileSync(path.join(__dirname, "Source/GlassConvert.h"), "utf8").split('R"JS(')[1].split(')JS"')[0];
assert.deepStrictEqual(convert.match(/%./g), ["%d", "%d", "%s", "%d", "%d", "%d", "%d", "%d"], "GlassConvert.h placeholders");
const values = [90, 7, "Glass", 10, 11, 12, 20, 30];
let arg = 0;
const runConversion = new Function("app", "CompItem", "return " + convert.replace(/%[ds]/g, () => values[arg++]));
for (const initialCount of [1, 2]) {
  class CompItem {}
  const prop = value => ({ value, numKeys: 0, setValue(next) { this.value = next; } });
  const makeLayer = (id, index) => ({ id, index, inPoint: 0, outPoint: 3, property: name =>
    name === "ADBE Effect Parade" ? { numProperties: 1, property: () => ({ matchName: "Glass", remove() {} }) } :
      { property: () => prop(100) } });
  const top = makeLayer(8, 1), source = makeLayer(7, 2);
  top.adjustmentLayer = true;
  const primary = prop(3), second = prop(0), count = prop(initialCount);
  const streams = { "Glass-0010": primary, "Glass-0020": second, "Glass-0030": count };
  top.property = () => ({ numProperties: 1, property: () => ({ matchName: "Glass", property: id => streams[id] }) });
  const comp = Object.assign(new CompItem(), { id: 90, numLayers: 2, layer: n => [top, source][n - 1] });
  let undo = 0;
  const app = { project: { numItems: 1, item: () => comp }, beginUndoGroup: () => undo++, endUndoGroup: () => undo-- };
  assert.strictEqual(runConversion(app, CompItem), "ok");
  assert.strictEqual(primary.value, 3);
  assert.strictEqual(second.value, 2);
  assert.strictEqual(count.value, initialCount === 1 ? 1 : 3);
  assert.strictEqual(undo, 0);
}

console.log("aftereffects params: ok");
