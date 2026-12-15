// Liquid Glass for Photoshop: live, non-destructive glass. No layer merging.
//
// A glass is a layer group:  Liquid Glass ┬ ◆glass[...]   ← the glass (engine pixels; settings in its name; add Layer Styles here)
//                                         ├ ◆shadow       ← shadow + dim halo (engine pixels)
//                                         ├ <shape layer> ← sources: shape/pixel/text layers; their outlines fuse into
//                                         └ <shape layer>    one liquid body (fills hidden, still fully editable)
// Outlines: shape layers are read as their actual vector paths and filled exactly by the engine; pixel layers by
// their own pixels. Every edit adds a history state; a poller notices it and re-renders. To read what lies *below*
// a glass it briefly hides the glass and everything above it inside a history suspension that is rolled back.

const log = require("./log.js");
window.addEventListener("error", (e) => log.error("Window error", e.error || e.message));
window.addEventListener("unhandledrejection", (e) => log.error("Unhandled rejection", e.reason));
document.addEventListener("uxpcommand", (e) => {
  if (e.commandId === "uxpdestroypanel") log.endSession();
  else if (e.commandId === "uxphidepanel") log.flush();
});
setInterval(log.flush, 2000);

const { app, core, action, imaging, constants } = require("photoshop");
const { entrypoints, shell } = require("uxp");
const { loadEngine } = require("./engine.js");
const { pathStream } = require("./paths.js");
const { OVERRIDE_PARAMS, renderLiquid } = require("./liquid.js");
const HELP = require("./help.js");
const { disclosure, info, infoIcon, suggestedLook } = require("./panel.js");
// Defaults, built-in looks and icons are shared with the Illustrator plug-in.
const { DEFAULTS, KEEP, LOOKS, icon, pad, applyLook, lookOf, curved, toSlider, fromSlider } = require("./looks.js");

const ANGLE = 0, DEPTH = 3, SHADOW = 13, GRAIN = 16, GRAIN_SIZE = 17, DIM = 18, GLOW = 25, STROKE = 31;
const BLENDS = ["Normal", "Screen", "Overlay", "Soft light", "Add", "Multiply"];
// Film formats by frame width (mm). Grain clumps ~0.018 mm, scaled by how many mm the document width represents.
const FORMATS = [["Super 8", 5.79], ["16 mm", 10.26], ["35 mm (36×24)", 36], ["Medium format 6×6", 56], ["Large format 4×5", 120]];
const GRAIN_MM = 0.018;
// Slider rows hold the parameter index, compatibility label, range, step, help ID and icon.
const ICON_COLOR = "#eef2f8";
const QUICK = [
  [5, "Frost", 0, 200, 1, "frost", "frost"],
  [2, "Lens", 0, 200, 1, "lens-bend", "lens"],
  [3, "Edge width", 1, 300, 1, "edge-width", "edge"],
  [1, "Shine", 0, 1, 0.01, "shine", "sparkle"],
];
const GROUPS = [
  { title: "Shape", icon: "glass", items: [
    [6, "Edge softness", 0, 100, 1, "edge-softness", "soft"],
    [20, "Merge", 0, 200, 1, "merge", "merge"],
    [47, "Dome", 0, 1, 0.01, "full-shape-lens", "lens"],
    [60, "Thickness", 0, 100, 1, "side-thickness", "emboss"],
    [61, "Thickness angle", -180, 180, 1, "side-angle", "angle"],
  ] },
  { title: "Light", icon: "sun", items: [
    { dial: ANGLE, label: "Direction", icon: "direction", help: "light-direction" },
    [42, "Edge glare", 0, 1, 0.01, "edge-glare", "sparkle"],
    [43, "Glare focus", 0, 1, 0.01, "glare-focus", "lens"],
    [44, "Glare size", 1, 100, 1, "glare-reach", "inward"],
    { color: [50, 51, 52], label: "Main light colour", icon: "palette", help: "main-light-colour" },
    { color: [53, 54, 55], label: "Opposite light colour", icon: "palette", help: "opposite-light-colour" },
    [56, "Backlight", 0, 1, 0.01, "edge-backlight", "glow"],
  ] },
  { title: "Colour", icon: "palette", items: [
    [7, "Brightness", -1, 1, 0.01, "brightness", "bright"],
    [8, "Vividness", 0, 2, 0.01, "vividness", "drop"],
    { color: [9, 10, 11], label: "Tint colour", icon: "palette", help: "tint-colour" },
    [12, "Tint amount", 0, 1, 0.01, "tint-amount", "amount"],
    [48, "Iridescence", 0, 1, 0.01, "rainbow-sheen", "prism"],
    [49, "Iridescence size", 1, 100, 1, "rainbow-width", "inward"],
  ] },
  { title: "Effects", icon: "finish", items: [
    [57, "Flutes", 0, 1, 0.01, "reeded-flutes", "lens"],
    [58, "Flute width", 2, 100, 1, "flute-width", "width"],
    [59, "Flute angle", -180, 180, 1, "flute-angle", "angle"],
  ] },
  { title: "Advanced", icon: "advanced", items: [
    [4, "Dispersion", 0, 100, 1, "rainbow-edge", "prism"],
    [45, "Fresnel", 0, 1, 0.01, "edge-fresnel", "rim"],
    [46, "Sharp rim", 0, 1, 0.01, "clear-rim", "soft"],
    [21, "Emboss", 0, 1, 0.01, "edge-bevel", "emboss"],
    [22, "Rim line", 0.2, 8, 0.1, "rim-line", "rim"],
    [23, "Glass type", 1, 2.4, 0.01, "refractive-index", "diamond"],
    [24, "Sheen", 0, 2, 0.01, "surface-sheen", "sheen"],
  ] },
];
const EFFECTS = [
  { title: "Drop shadow", icon: "shadow", toggle: SHADOW, on: 0.25, items: [
    [13, "Darkness", 0, 1, 0.01, "shadow-darkness", "amount"],
    [14, "Softness", 0, 100, 1, "shadow-blur", "blur"],
    [15, "Drop", -50, 50, 1, "shadow-drop", "down"],
  ] },
  { title: "Dim background", icon: "moon", toggle: DIM, on: 0.3, items: [
    [18, "Amount", 0, 1, 0.01, "backdrop-dim", "amount"],
    [19, "Spread", 0, 200, 1, "dim-spread", "spread"],
  ] },
  { title: "Inner glow", icon: "glow", toggle: GLOW, on: 0.5, items: [
    [25, "Amount", 0, 1, 0.01, "inner-glow", "amount"],
    [26, "Size", 1, 100, 1, "inner-glow-size", "inward"],
    { color: [27, 28, 29], label: "Glow colour", icon: "palette", help: "inner-glow-colour" },
    { select: 30, label: "Blend mode", icon: "blend", options: BLENDS, help: "inner-glow-blend" },
  ] },
  { title: "Stroke", icon: "stroke", toggle: STROKE, on: 2, items: [
    [31, "Width", 0, 50, 0.5, "stroke-width", "width"],
    { select: 34, label: "Fill", icon: "fill", options: ["Solid colour", "Gradient"], help: "stroke-fill" },
    { color: [36, 37, 38], label: "Colour", icon: "palette", help: "stroke-colour" },
    [32, "Opacity", 0, 1, 0.01, "stroke-opacity", "opacity"],
    { color: [39, 40, 41], label: "End colour", icon: "gradient", help: "stroke-end-colour" },
    [33, "End opacity", 0, 1, 0.01, "stroke-end-opacity", "opacity"],
    [35, "Angle", -180, 180, 1, "stroke-angle", "angle"],
  ] },
  { title: "Film grain", icon: "grain", toggle: GRAIN, on: 0.25, items: [
    { formats: true, icon: "film", help: "film-size" },
    [16, "Amount", 0, 1, 0.01, "grain-amount", "amount"],
    [17, "Size", 0.5, 12, 0.1, "grain-size", "size"],
  ] },
];
const SECTIONS = [{ items: QUICK }, ...GROUPS, ...EFFECTS];
// shortcut: params live in the render layer name (survives save/copy/other machines); move to layer XMP once verified in PS.
const TAG = "◆glass", UNDER = "◆shadow";
// The engine's two layers live in one folder at the bottom of the glass group, so the Layers panel shows the
// user's shapes (what they move and style) and a single "don't touch" folder. Photoshop can't hide layers outright.
const BOX = "◆ glass render (automatic)";

const $ = (id) => document.getElementById(id);
// While the pointer is over a setting the status bar shows its explanation; real status waits in lastStatus.
let lastStatus = "", hovering = false;
const status = (s) => {
  lastStatus = s;
  if (!hovering) $("status").textContent = s;
};
let engine, engineError = "";
let params = DEFAULTS.slice();
let busy = false, timer = null, pendingParams = null;
const queued = [];
let seen = ""; // last history state handled by the live poller

// Keep the active step for the alert and the last 64 steps for reports.
let step = "start";
function at(s) {
  step = s;
  log.breadcrumb(s);
}
const { describe } = log;

const layerRefs = (layers) => layers.map((layer) => `${layer.id}/${layer.kind}`).join(", ");
async function batchPlay(commands, layers, operation) {
  const refs = layerRefs(layers);
  const context = `batchPlay ${operation} (${commands.map((command) => command._obj).join(", ")}) layers [${refs}]`;
  log.breadcrumb(context);
  try {
    const results = await action.batchPlay(commands, {});
    for (const [i, result] of results.entries()) {
      if (result && String(result._obj).toLowerCase() === "error") {
        throw new Error(`${commands[i]._obj} at index ${i}, Photoshop code ${result.result}: ${result.message || "command failed"}`);
      }
    }
    return results;
  } catch (e) {
    log.error(context, e);
    throw e;
  }
}

async function suspendHistory(ctx, doc, name, operation, layers) {
  const context = `suspendHistory ${operation} layers [${layerRefs(layers)}]`;
  at(context);
  try {
    return await ctx.hostControl.suspendHistory({ documentID: doc.id, name });
  } catch (e) {
    log.error(context, e);
    throw e;
  }
}

async function resumeHistory(ctx, suspension, commit, operation) {
  const context = `resumeHistory ${operation} commit=${commit}`;
  log.breadcrumb(context);
  try {
    await ctx.hostControl.resumeHistory(suspension, commit);
  } catch (e) {
    step = context;
    log.error(context, e);
    throw e;
  }
}

const rounded = (values) => values.map((v) => Math.round(v * 100) / 100);
function encodeName(p, merge, overrides = {}) {
  const values = rounded(p);
  if (merge === undefined && !Object.keys(overrides).length) return TAG + JSON.stringify(values);
  while (values.length > 16 && values[values.length - 1] === DEFAULTS[values.length - 1]) values.pop();
  return TAG + JSON.stringify([values, merge ?? null, overrides]);
}
function decodeName(name) {
  try {
    const a = JSON.parse(name.slice(TAG.length));
    const [values, merge, stored] = Array.isArray(a?.[0]) ? a : [a];
    const p = pad(values);
    if (!p) return null;
    const overrides = {};
    for (const [id, v] of Object.entries(stored || {})) {
      if (/^\d+$/.test(id) && Array.isArray(v) && v.length === OVERRIDE_PARAMS.length + 1 && v.every(Number.isFinite)) {
        overrides[id] = v;
      }
    }
    return { p, merge: typeof merge === "boolean" ? merge : undefined, overrides };
  } catch (e) {
    return null;
  }
}
const readSettings = (g) => decodeName(g.render.name) || { p: DEFAULTS, overrides: {} };
const mergeEnabled = (g, settings) => (settings.merge ?? true) && g.sources.length > 1;
const isOurs = (l) => l.name.startsWith(TAG) || l.name.startsWith(UNDER) || l.name === BOX;
// Plain pixel layers crash Photoshop when read as a glass outline: only shapes (and text/smart objects) are sources.
const isRaster = (l) => l.kind === constants.LayerKind.NORMAL || l.kind === "pixel";
const isText = (l) => l.kind === constants.LayerKind.TEXT || l.kind === "text";

// Photoshop's layer collections aren't real arrays (concat/spread on them throw "Cannot convert a Symbol value
// to a string"): copy by index before using array-only operations.
function list(layers) {
  const out = [];
  for (let i = 0; i < layers.length; i++) out.push(layers[i]);
  return out;
}

function glassParts(group) {
  if (!group || !group.layers) return null;
  const box = group.layers.find((l) => l.name === BOX && l.layers);
  // Glass from 0.5 and earlier keeps its engine layers directly in the group; they move into the box on next render.
  const pool = box ? list(box.layers).concat(list(group.layers)) : group.layers;
  const render = pool.find((l) => l.name.startsWith(TAG));
  const under = pool.find((l) => l.name.startsWith(UNDER));
  const sources = group.layers.filter((l) => !isOurs(l) && !l.layers && !isRaster(l));
  return render && sources.length ? { group, box, render, under, sources } : null;
}
function allGlass(layers, out = []) {
  for (const l of layers) {
    const g = glassParts(l);
    if (g) out.push(g);
    else if (l.layers) allGlass(l.layers, out);
  }
  return out; // top to bottom
}
function glassOf(layer) {
  for (let l = layer; l; l = l.parent) {
    const g = glassParts(l);
    if (g) return g;
  }
  return null;
}
const contains = (group, id) => group.layers.some((l) => l.id === id || (l.layers && contains(l, id)));
function layersAbove(list, id, out = []) {
  for (const l of list) {
    if (l.id === id) return out;
    if (l.layers && contains(l, id)) return layersAbove(l.layers, id, out);
    out.push(l);
  }
  return out;
}

// Copies a getPixels/getSelection result into a region-sized buffer (zero where there is no data):
// RGBA when `ch` = 4, a single channel when `ch` = 1 (`pick` = which source component).
async function toRegion(res, region, ch, pick) {
  const w = region.right - region.left, h = region.bottom - region.top;
  const out = new Uint8Array(w * h * ch);
  try {
    const d = res.imageData, b = res.sourceBounds, n = d.components;
    const src = await d.getData({ chunky: true });
    const ox = b.left - region.left, oy = b.top - region.top;
    const k = pick === "alpha" ? (n === 4 || n === 2 ? n - 1 : -1) : 0;
    for (let y = 0; y < d.height; y++) {
      for (let x = 0; x < d.width; x++) {
        const s = (y * d.width + x) * n, o = ((oy + y) * w + ox + x) * ch;
        if (ch === 1) {
          out[o] = k < 0 ? 255 : src[s + k];
        } else {
          out[o] = src[s]; out[o + 1] = src[s + 1]; out[o + 2] = src[s + 2];
          out[o + 3] = n === 4 ? src[s + 3] : 255;
        }
      }
    }
  } finally {
    res.imageData.dispose();
  }
  return out;
}

// The website shares engine.js, so capture engine failures at the Photoshop boundary.
function callEngine(context, fn) {
  log.breadcrumb(context);
  const started = Date.now();
  try {
    return fn();
  } catch (e) {
    log.breadcrumb(`${context} failed in ${Date.now() - started} ms`);
    log.error(context, e);
    throw e;
  }
}

function renderEngine(p, backdrop, masks, w, h) {
  return callEngine(`${engine.kind} render params=${p.length} w=${w} h=${h}`,
    () => engine.render(new Float32Array(p), backdrop, masks, w, h));
}

function fillOutline(result, doc, layer, region) {
  const comps = result && result.pathContents && result.pathContents.pathComponents;
  const stream = pathStream(comps, layer.boundsNoEffects || layer.bounds, doc.resolution, region);
  if (!stream) return null;
  const w = region.right - region.left, h = region.bottom - region.top;
  return callEngine(`${engine.kind} fill w=${w} h=${h} layer [${layerRefs([layer])}]`, () => engine.fill(stream, w, h));
}

// Exact outline of a layer's vector mask (shape layers, live shapes, pen paths), filled by the engine.
// Returns null when the layer has no vector mask (or it can't be placed reliably: pixels are used instead).
async function readVectorMask(doc, layer, region) {
  const [r] = await batchPlay([{
    _obj: "get",
    _target: [{ _ref: "path", _enum: "path", _value: "vectorMask" }, { _ref: "layer", _id: layer.id }],
  }], [layer], "get vector mask");
  return fillOutline(r, doc, layer, region);
}

// Shape mask of one source layer: vector path → own pixels → transparency selection. null = nothing here.
// Exact letter outlines of a text layer: make a work path from the text and read it. Runs inside the peek
// suspension, which is rolled back, so the work path never stays in the document and the text stays editable.
async function readTextMask(doc, layer, region) {
  await batchPlay([
    { _obj: "select", _target: [{ _ref: "layer", _id: layer.id }], makeVisible: false },
    { _obj: "make", _target: [{ _ref: "path", _property: "workPath" }], from: { _ref: "textLayer", _enum: "ordinal", _value: "targetEnum" } },
  ], [layer], "make text work path");
  const [r] = await batchPlay([{ _obj: "get", _target: [{ _ref: "path", _property: "workPath" }] }], [layer], "get text work path");
  return fillOutline(r, doc, layer, region);
}

async function readShapeMask(doc, layer, region) {
  let mask = null;
  try {
    mask = isText(layer) ? await readTextMask(doc, layer, region) : await readVectorMask(doc, layer, region);
  } catch (e) {
    log.error(`Read vector outline layer [${layerRefs([layer])}]`, e);
  }
  if (!mask) {
    at(`read outline pixels layer [${layerRefs([layer])}]`);
    try {
      mask = await toRegion(await imaging.getPixels({ documentID: doc.id, layerID: layer.id, sourceBounds: region, componentSize: 8 }), region, 1, "alpha");
    } catch (e) {
      log.error(`Read outline pixels layer [${layerRefs([layer])}]`, e);
      log.write("warn", `Falling back to layer transparency [${layerRefs([layer])}]`);
    }
  }
  if (!mask || !mask.some((v) => v > 0)) {
    // Last resort (e.g. text layers): load the layer's transparency as a selection.
    await batchPlay([{
      _obj: "set",
      _target: [{ _ref: "channel", _property: "selection" }],
      to: { _ref: [{ _ref: "channel", _enum: "channel", _value: "transparencyEnum" }, { _ref: "layer", _id: layer.id }] },
    }], [layer], "load transparency selection");
    try {
      mask = await toRegion(await imaging.getSelection({ documentID: doc.id, sourceBounds: region }), region, 1);
    } catch (e) {
      log.error(`Read transparency selection layer [${layerRefs([layer])}]`, e);
      return null;
    }
    // With no selection Photoshop reports "everything selected": a full box means the outline wasn't read.
    if (mask.every((v) => v === 255)) throw new Error(`couldn't read outline for layer [${layerRefs([layer])}]: transparency returned a full selection`);
  }
  return mask.some((v) => v > 0) ? mask : null;
}

// Moves the engine layers into the folder at the bottom of the glass group (shapes sit above it with
// fill 0, so the glass still shows through and any styles on the shapes draw on top of the glass).
async function packEngineLayers(doc, g, under) {
  const box = await doc.createLayerGroup({ name: BOX, fromLayers: [g.render, under] });
  const last = g.group.layers[g.group.layers.length - 1];
  if (last.id !== box.id) box.move(last, constants.ElementPlacement.PLACEAFTER);
  return box;
}

// Small picture of a render (look thumbnails): backdrop, then shadow, then glass, scaled to ≤ 320 px wide.
const PREVIEW_W = 320;
function previewPixels(backdrop, out, w, h) {
  const s = Math.max(1, w / PREVIEW_W, h / 200);
  const tw = Math.max(1, Math.floor(w / s)), th = Math.max(1, Math.floor(h / s));
  const rgb = new Uint8Array(tw * th * 3);
  for (let y = 0; y < th; y++) {
    for (let x = 0; x < tw; x++) {
      const i = (Math.floor(y * s) * w + Math.floor(x * s)) * 4, o = (y * tw + x) * 3;
      const ua = out.under[i + 3] / 255, ga = out.glass[i + 3] / 255;
      for (let c = 0; c < 3; c++) {
        const v = backdrop[i + c] * (1 - ua) + out.under[i + c] * ua;
        rgb[o + c] = v * (1 - ga) + out.glass[i + c] * ga;
      }
    }
  }
  return { rgb, tw, th };
}

// Union of the shapes plus room for lens reach, shadow, dim halo and liquid bridges, clipped to the document.
function regionOf(doc, bs, p) {
  const b = {
    left: Math.min(...bs.map((x) => x.left)), top: Math.min(...bs.map((x) => x.top)),
    right: Math.max(...bs.map((x) => x.right)), bottom: Math.max(...bs.map((x) => x.bottom)),
  };
  // The blur reaches p[5] px, so read that much extra backdrop: content just outside the shape blurs in too.
  const lens = Math.min(300, ((Math.min(p[3], 24) + Math.max(0, p[3] - 24) * 0.25) * p[2]) / 100 * 4);
  const m = Math.ceil(Math.max(p[3], lens, p[14] * 1.5 + Math.abs(p[15]), p[18] > 0 ? p[19] * 1.5 : 0, p[20]) + p[5] * 2) + 4;
  return {
    left: Math.max(0, Math.floor(b.left - m)), top: Math.max(0, Math.floor(b.top - m)),
    right: Math.min(doc.width, Math.ceil(b.right + m)), bottom: Math.min(doc.height, Math.ceil(b.bottom + m)),
  };
}

async function renderGlass(ctx, doc, g) {
  const started = Date.now();
  const ref = layerRefs([g.group]);
  const settings = readSettings(g);
  const p = settings.p.slice();
  if (!mergeEnabled(g, settings)) p[20] = 0;
  const overrideValues = g.sources.map((s) => settings.overrides[s.id]);
  const margin = p.slice();
  for (const v of overrideValues) {
    if (v?.[0]) {
      margin[2] = Math.max(margin[2], v[2]);
      margin[5] = Math.max(margin[5], v[3]);
    }
  }
  if (!engine) throw new Error("glass engine failed to load: " + engineError);

  // Peek: measure shapes, read outlines + backdrop, then roll back (restores fill, selection and visibility)
  // so the document is untouched.
  const peek = await suspendHistory(ctx, doc, "Liquid Glass", "read outlines and backdrop", g.sources);
  const masks = [], overrides = [];
  let backdrop, region, w = 0, h = 0;
  try {
    // Sources sit at fill 0 (they are the glass), and Photoshop then reports them as empty: no bounds, no pixels.
    // Give them their fill back for the peek so they measure and read correctly; the rollback restores fill 0.
    at("measure shapes");
    for (const s of g.sources) if (s.fillOpacity !== 100) s.fillOpacity = 100;
    region = regionOf(doc, g.sources.map((s) => s.bounds), margin);
    w = region.right - region.left;
    h = region.bottom - region.top;
    if (w <= 0 || h <= 0) return;
    at(`render glass [${ref}] ${w}x${h} sources=${g.sources.length}`);
    at("read shape outlines");
    for (const [i, s] of g.sources.entries()) {
      at(`read outline layer [${layerRefs([s])}]`);
      const mk = await readShapeMask(doc, s, region);
      if (mk) {
        masks.push(mk);
        overrides.push(overrideValues[i]);
      }
    }
    at("hide glass and layers above");
    for (const l of [g.group, ...layersAbove(doc.layers, g.group.id)]) if (l.visible) l.visible = false;
    at("read backdrop composite");
    const composite = { documentID: doc.id, sourceBounds: region, componentSize: 8, colorSpace: "RGB" };
    backdrop = await toRegion(await imaging.getPixels(composite), region, 4);
  } catch (e) {
    log.error(step, e);
    throw e;
  } finally {
    await resumeHistory(ctx, peek, false, "roll back outline and backdrop read");
  }
  if (!masks.length) throw new Error(`glass [${ref}] has no visible shape to turn into glass`);

  at(`engine render ${w}x${h} (${engine.kind})`);
  const all = new Uint8Array(masks.length * w * h);
  masks.forEach((mk, i) => all.set(mk, i * w * h));
  const out = renderLiquid(renderEngine, p, backdrop, all, overrides, w, h);
  at("prepare glass and shadow pixels");
  const opts = { width: w, height: h, components: 4, chunky: true, colorSpace: "RGB" };
  const glassImg = await imaging.createImageDataFromBuffer(out.glass, opts);
  const underImg = await imaging.createImageDataFromBuffer(out.under, opts);
  try {
    const keep = await suspendHistory(ctx, doc, "Liquid Glass", "write glass and shadow", [g.render, ...(g.under ? [g.under] : [])]);
    // Glass made before 0.4 has no separate shadow layer: add it under the glass.
    let under = g.under;
    if (!under) {
      at("create missing shadow layer");
      under = await (doc.createPixelLayer ? doc.createPixelLayer({ name: UNDER }) : doc.createLayer({ name: UNDER }));
      under.move(g.render, constants.ElementPlacement.PLACEAFTER);
    }
    if (!g.box) at("pack engine layers");
    const box = g.box || (await packEngineLayers(doc, g, under));
    // 0.5.1–0.5.4 locked this folder, which makes Photoshop refuse our writes: unlock it (and its layers) for good.
    for (const l of [box, g.render, under]) {
      try {
        if (l.allLocked) l.allLocked = false;
      } catch (e) { /* older Photoshop without lock properties: nothing was locked */ }
    }
    // Shapes dragged into the glass later still show their fill: hide it, they're glass now.
    at("hide source fills");
    for (const s of g.sources) if (s.fillOpacity !== 0) s.fillOpacity = 0;
    const at0 = { left: region.left, top: region.top };
    at(`putPixels glass layer [${layerRefs([g.render])}] ${w}x${h}`);
    await imaging.putPixels({ documentID: doc.id, layerID: g.render.id, imageData: glassImg, replace: true, targetBounds: at0 });
    at(`putPixels shadow layer [${layerRefs([under])}] ${w}x${h}`);
    await imaging.putPixels({ documentID: doc.id, layerID: under.id, imageData: underImg, replace: true, targetBounds: at0 });
    await resumeHistory(ctx, keep, true, "commit glass and shadow write");
    const selected = doc.activeLayers[0] && glassOf(doc.activeLayers[0]);
    if (selected && selected.group.id === g.group.id) {
      backdropSample = { doc: doc.id, group: g.group.id, rgb: sampleBackdrop(backdrop, w, h), masks: masks.length };
      updateContext(doc, g);
    }
    log.breadcrumb(`Rendered glass [${ref}] ${w}x${h} masks=${masks.length} engine=${engine.kind} in ${Date.now() - started} ms`, "info");
  } finally {
    glassImg.dispose();
    underImg.dispose();
  }
}

const historyKey = (doc) => doc.id + ":" + doc.activeHistoryState.id;

// Runs `fn(ctx, doc)` modally, then re-renders every glass bottom-to-top (lower glass is backdrop for upper).
async function run(name, fn, doc = app.activeDocument) {
  if (!doc) return;
  if (busy) {
    // Preserve edits to different controls and sources while Photoshop is busy.
    if (fn || !queued.some((request) => request[2].id === doc.id)) queued.push([name, fn, doc]);
    return;
  }
  busy = true;
  const t = Date.now();
  try {
    at(name);
    let n = 0;
    await core.executeAsModal(async (ctx) => {
      if (app.activeDocument?.id !== doc.id) return;
      if (fn) await fn(ctx, doc);
      at("find glass layers");
      const list = allGlass(doc.layers).reverse();
      n = list.length;
      at(`${name}: glass count=${n}`);
      for (const g of list) await renderGlass(ctx, doc, g);
    }, { commandName: name });
    if (n) {
      const update = `${n} glass updated in ${Date.now() - t} ms (${engine.kind})`;
      log.breadcrumb(`${name}: ${update}`, "info");
      status(update);
    }
  } catch (e) {
    const msg = `failed at "${step}": ${describe(e)}`;
    log.error(`${name} failed at "${step}" after ${Date.now() - t} ms`, e);
    status(msg);
    core.showAlert({ message: "Liquid Glass " + msg });
  } finally {
    try {
      seen = historyKey(doc); // our own history state must not trigger another render
    } catch (e) { /* document closed meanwhile */ }
    busy = false;
    if (queued.length) run(...queued.shift());
  }
}

// Live updates: every edit (move, transform, path/point edits, live-shape changes, paint…) adds a history state.
// shortcut: re-renders every glass on any change; dirty-region tracking when docs get heavy.
function poll() {
  try {
    if (busy || !engine || !$("live").checked) return;
    const doc = app.activeDocument;
    if (!doc) return;
    const key = historyKey(doc);
    if (key === seen) return;
    seen = key;
    const states = doc.historyStates;
    // Stepped back with undo: never render there, or the redo steps would be lost.
    if (states[states.length - 1].id !== doc.activeHistoryState.id) return;
    if (allGlass(doc.layers).length) run("Update Liquid Glass");
  } catch (e) {
    // Usually a document closing or switching; retried next tick. Shown so a real failure isn't silent.
    log.error("Live update check", e);
    status("Live update check failed: " + describe(e));
  }
}

// Selected layers become one glass; selected layers plus an existing glass are added to that glass.
function makeGlass() {
  const doc = app.activeDocument;
  log.breadcrumb(`Make Glass selected layers [${doc ? layerRefs(list(doc.activeLayers)) : ""}]`);
  if (!doc || !doc.activeLayers.length) return status("Select one or more shape or text layers first.");
  if (doc.mode !== constants.DocumentMode.RGB) return status("Liquid Glass needs an RGB document.");
  const target = doc.activeLayers.map(glassOf).find(Boolean);
  const shapes = doc.activeLayers.filter((l) => !glassOf(l) && !l.layers && !l.isBackgroundLayer);
  if (!shapes.length) return status(target ? "Also select the shapes to add to this glass." : "Pick shape or text layers (not the background or groups).");
  const raster = shapes.filter(isRaster);
  if (raster.length) {
    const msg = `"${raster[0].name}" is a pixel (raster) layer. Liquid Glass needs a shape or text layer: draw one with a Shape tool, the Pen tool in Shape mode, or the Type tool.`;
    status(msg);
    log.write("warn", `Make Glass rejected raster layers [${layerRefs(raster)}]`);
    return void core.showAlert({ message: msg });
  }

  run(target ? "Add to Liquid Glass" : "Make Liquid Glass", async (ctx) => {
    const name = target ? "Add to Liquid Glass" : "Make Liquid Glass";
    const h = await suspendHistory(ctx, doc, name, name, target ? [...shapes, target.group] : shapes);
    if (target) {
      at("add shapes to glass");
      for (const s of shapes) s.move(target.group.layers[0], constants.ElementPlacement.PLACEBEFORE); // above the engine folder
    } else {
      at("create group");
      const group = await doc.createLayerGroup({ name: "Liquid Glass", fromLayers: shapes });
      // Edge thickness scales with the shapes (a quarter of the smallest short side), so big layers get a strong lens too.
      const short = Math.min(...shapes.map((s) => Math.min(s.bounds.right - s.bounds.left, s.bounds.bottom - s.bounds.top)));
      params[DEPTH] = Math.round(Math.min(200, Math.max(8, 0.25 * short)));
      // Frost scales the same way: the look's value is for a 200 px shape, so each look keeps its own strength at any size.
      if (params[5] > 0) params[5] = Math.round(Math.min(200, Math.max(1, (params[5] * short) / 200)));
      showParams();
      at("create glass layers");
      const make = (name) => (doc.createPixelLayer ? doc.createPixelLayer({ name }) : doc.createLayer({ name }));
      const render = await make(encodeName(params));
      render.move(group.layers[0], constants.ElementPlacement.PLACEBEFORE);
      const under = await make(UNDER);
      under.move(render, constants.ElementPlacement.PLACEAFTER);
      const g = glassParts(group);
      if (!g) throw new Error("could not build glass group");
      await packEngineLayers(doc, g, under);
    }
    await resumeHistory(ctx, h, true, name);
  });
}

// Writes panel params onto the selected glass, then re-renders.
function saveGlassSettings(doc, g, edit) {
  return run("Liquid Glass Settings", async (ctx) => {
    const h = await suspendHistory(ctx, doc, "Liquid Glass Settings", "apply settings", [g.render]);
    let commit = false;
    try {
      const settings = readSettings(g);
      edit(settings);
      g.render.name = encodeName(settings.p, settings.merge, settings.overrides);
      commit = true;
    } finally {
      await resumeHistory(ctx, h, commit, "apply settings");
    }
  }, doc);
}
function applyParams() {
  const doc = app.activeDocument;
  const g = doc && glassOf(doc.activeLayers[0]);
  if (g) {
    const p = params.slice();
    flushParams();
    saveParams(doc, g, p);
  }
}
function saveParams(doc, g, p) {
  return saveGlassSettings(doc, g, (settings) => { settings.p = p; });
}
function flushParams() {
  clearTimeout(timer);
  if (!pendingParams) return;
  const edit = pendingParams;
  pendingParams = null;
  saveParams(...edit);
}
function applySoon() {
  const doc = app.activeDocument;
  const g = doc && glassOf(doc.activeLayers[0]);
  if (!g) return;
  if (pendingParams && (pendingParams[0].id !== doc.id || pendingParams[1].group.id !== g.group.id)) flushParams();
  pendingParams = [doc, g, params.slice()];
  clearTimeout(timer);
  timer = setTimeout(flushParams, 120);
}

// Opens Photoshop's Layer Style dialog on a glass shape: strokes (solid/gradient), glows, shadows, all stackable.
async function editEffects() {
  const doc = app.activeDocument;
  const g = doc && ((doc.activeLayers.length && glassOf(doc.activeLayers[0])) || allGlass(doc.layers)[0]);
  if (!g) return status("Make a glass first.");
  // Effects go on a shape (the selected one, else the first): shape layers keep their effects at fill 0, and a
  // stroke there traces the real vector edge.
  const shape = doc.activeLayers.find((l) => g.sources.some((s) => s.id === l.id)) || g.sources[0];
  const ref = [{ _ref: "layer", _id: shape.id }];
  try {
    await core.executeAsModal(async () => {
      await batchPlay([{ _obj: "select", _target: ref, makeVisible: false }], [shape], "select Layer Style target");
      // Start the dialog from the layer's existing effects so nothing is lost.
      const [cur] = await batchPlay([{ _obj: "get", _target: [{ _property: "layerEffects" }, ...ref] }], [shape], "get layer effects");
      const existing = cur && cur.layerEffects ? cur.layerEffects : { _obj: "layerEffects", scale: { _unit: "percentUnit", _value: 100 } };
      await batchPlay([{
        _obj: "set",
        _target: [{ _ref: "property", _property: "layerEffects" }, ...ref],
        to: existing,
        _options: { dialogOptions: "display" },
      }], [shape], "open Layer Style dialog");
    }, { commandName: "Glass edge effects", interactive: true });
  } catch (e) {
    log.error("Edit glass edge effects", e);
    status(`"${shape.name}" is selected: double-click it (or click fx in the Layers panel) to add strokes, glows and shadows.`);
  }
}

// ---- Panel ----

const fmt = (v) => String(Math.round(v * 100) / 100);

function showParams() {
  if ($("strip").firstChild) markLook();
  updateHero();
  // Gradient-only stroke settings show only while the stroke is a gradient.
  for (const id of ["p33", "p35", "hex39"]) {
    const r = id.startsWith("hex") ? $(id).parentNode.parentNode : $(id).parentNode;
    r.style.display = params[34] >= 0.5 ? "" : "none";
  }
  for (const s of SECTIONS) {
    for (const it of s.items) {
      if (Array.isArray(it)) {
        const slider = $("p" + it[0]);
        slider.value = toSlider(params[it[0]], it[2], it[3]);
        const fill = (Number(slider.value) - Number(slider.min)) / (Number(slider.max) - Number(slider.min));
        slider.style.setProperty?.("--fill", fill * 100 + "%");
        $("n" + it[0]).value = fmt(params[it[0]]);
        // Edge width and merge are sized to the shape, so they always differ from the default: no marker for them.
        const changed = !KEEP.includes(it[0]) && Math.abs(params[it[0]] - DEFAULTS[it[0]]) > 1e-4;
        slider.parentNode.className = changed ? "param changed" : "param";
      } else if (it.dial !== undefined) {
        const a = (params[it.dial] * Math.PI) / 180;
        $("knob").style.left = 10 + 9 * Math.sin(a) + "px"; // 28 px dial, 6 px knob
        $("knob").style.top = 10 - 9 * Math.cos(a) + "px";
        $("n" + it.dial).value = fmt(params[it.dial]);
      } else if (it.select !== undefined) {
        $("s" + it.select).value = String(Math.round(params[it.select]));
      } else if (it.color) {
        const hex = "#" + it.color.map((i) => Math.round(Math.min(1, Math.max(0, params[i])) * 255).toString(16).padStart(2, "0")).join("");
        $("hex" + it.color[0]).value = hex;
        $("sw" + it.color[0]).style.backgroundColor = hex;
      }
    }
    if (s.toggle !== undefined) {
      $("t" + s.toggle).checked = params[s.toggle] > 0;
      $("b" + s.toggle).style.opacity = params[s.toggle] > 0 ? "1" : "0.4";
    }
  }
}
function syncFromSelection() {
  const doc = app.activeDocument;
  const g = doc && doc.activeLayers.length && glassOf(doc.activeLayers[0]);
  updateContext(doc, g);
  if (g) {
    const pending = pendingParams && pendingParams[0].id === doc.id && pendingParams[1].group.id === g.group.id;
    params = (pending ? pendingParams[2] : readSettings(g).p).slice();
    showParams();
  }
  // Clicking the glass on the canvas lands on an engine layer; hand the selection to the shapes, which are what
  // the user moves, reshapes and styles.
  if (g && !busy && doc.activeLayers.every(isOurs)) {
    core.executeAsModal(async () => {
      await batchPlay(g.sources.map((s, i) => ({
        _obj: "select", _target: [{ _ref: "layer", _id: s.id }], makeVisible: false,
        ...(i && { selectionModifier: { _enum: "selectionModifierType", _value: "addToSelection" } }),
      })), g.sources, "select glass sources");
    }, { commandName: "Select glass shapes" }).catch((e) => {
      log.error("Select glass sources", e);
      status("Select the shape layers to move the glass. (" + describe(e) + ")");
    });
  }
}

function setParam(i, v) {
  params[i] = v;
  showParams();
  applySoon();
}

function numberBox(i, min, max) {
  const n = document.createElement("input");
  n.setAttribute("type", "number");
  n.id = "n" + i;
  n.className = "num";
  n.addEventListener("change", () => {
    const v = Number(n.value);
    if (Number.isFinite(v)) setParam(i, Math.min(max, Math.max(min, v)));
    else showParams();
  });
  return n;
}

function sampleBackdrop(pixels, w, h) {
  const rgb = [0, 0, 0];
  let n = 0;
  for (let y = 0; y < 8; y++) {
    for (let x = 0; x < 8; x++) {
      const i = (Math.floor((y + 0.5) * h / 8) * w + Math.floor((x + 0.5) * w / 8)) * 4;
      if (!pixels[i + 3]) continue;
      for (let c = 0; c < 3; c++) rgb[c] += pixels[i + c];
      n++;
    }
  }
  return n ? rgb.map((v) => v / n) : null;
}

let backdropSample, suggestion;
function updateContext(doc, g) {
  const sources = g ? g.sources : doc ? list(doc.activeLayers).filter((l) => !l.layers && !isRaster(l)) : [];
  const sample = g && backdropSample && backdropSample.doc === doc.id && backdropSample.group === g.group.id ? backdropSample : null;
  $("letters").style.display = sources.some(isText) ? "" : "none";
  updateLiquidControls(doc, g, sources.length);
  suggestion = LOOKS.find((look) => look.name === suggestedLook(sample && sample.rgb));
  $("suggestion").textContent = "Try " + suggestion.name;
  $("suggestion").style.display = doc ? "" : "none";
}

function selectedSource(doc, g) {
  if (g && doc.activeLayers?.length === 1) return g.sources.find((s) => s.id === doc.activeLayers[0].id);
}

const OVERRIDE_FIELDS = [
  ["bulge", 1, 1, 0.01], ["lens", 2, 200, 1], ["frost", 3, 200, 1],
  ["tint-colour", 4], ["tint-amount", 7, 1, 0.01],
];
const MERGE_FRAMES = [
  "M6 2C5 4 2 6 2 9a4 4 0 0 0 8 0c0-3-3-5-4-7ZM20 2c-1 2-4 4-4 7a4 4 0 0 0 8 0c0-3-3-5-4-7Z",
  "M8 2C7 4 4 6 4 9a4 4 0 0 0 8 0c0-3-3-5-4-7ZM18 2c-1 2-4 4-4 7a4 4 0 0 0 8 0c0-3-3-5-4-7Z",
  "M8 2C7 4 4 6 4 9a4 4 0 0 0 7 2.6c1-1.2 3-1.2 4 0A4 4 0 0 0 22 9c0-3-3-5-4-7-1 2-3 3.5-4 5.5a1.13 1.13 0 0 1-2 0C11 5.5 9 4 8 2Z",
];
const reducedMotion = window.matchMedia?.("(prefers-reduced-motion: reduce)");
let panelVisible = false, mergeTimer = null;

function updateMergeMotion() {
  const animate = panelVisible && !reducedMotion?.matches &&
    $("panelBody").style.display !== "none" && $("liquidGroup").style.display !== "none";
  if (animate === (mergeTimer !== null)) return;
  const path = $("mergeIcon").querySelector("path");
  if (!animate) {
    clearInterval(mergeTimer);
    mergeTimer = null;
    path.setAttribute("d", MERGE_FRAMES[0]);
    return;
  }
  // UXP can repaint SVG attributes without relying on CSS keyframes.
  let step = 0;
  mergeTimer = setInterval(() => {
    step = (step + 1) % 4;
    path.setAttribute("d", MERGE_FRAMES[Math.min(step, 4 - step)]);
  }, 750);
}

function updateLiquidControls(doc, g, count) {
  const settings = g && readSettings(g);
  const merge = settings && mergeEnabled(g, settings);
  $("liquidGroup").style.display = g && count > 1 ? "" : "none";
  updateMergeMotion();
  $("liquidMerge").checked = !!merge;
  $("p20").parentNode.style.display = merge ? "" : "none";
  const source = selectedSource(doc, g);
  $("sourceOverride").style.display = source ? "" : "none";
  if (!source) return;
  const values = settings.overrides[source.id] || [0, ...OVERRIDE_PARAMS.map((i) => settings.p[i])];
  $("overrideOn").checked = !!values[0];
  $("overrideFields").style.display = values[0] ? "" : "none";
  for (const [field, index, max] of OVERRIDE_FIELDS) {
    $("override-" + field).value = max === undefined
      ? "#" + values.slice(index, index + 3).map((v) => Math.round(v * 255).toString(16).padStart(2, "0")).join("")
      : fmt(values[index]);
  }
}

function editLiquid(edit) {
  const doc = app.activeDocument;
  const g = doc && glassOf(doc.activeLayers[0]);
  if (!g) return;
  const source = selectedSource(doc, g);
  flushParams();
  return saveGlassSettings(doc, g, (settings) => edit(settings, source));
}

function editOverride(index, replacement) {
  return editLiquid((settings, source) => {
    if (!source) return;
    const values = settings.overrides[source.id] || [0, ...OVERRIDE_PARAMS.map((i) => settings.p[i])];
    values.splice(index, replacement.length, ...replacement);
    settings.overrides[source.id] = values.map((v) => Math.round(v * 1000) / 1000);
  });
}

function buildLiquidControls() {
  const checkbox = (id, help, change) => {
    const input = document.createElement("input");
    input.id = id;
    input.setAttribute("type", "checkbox");
    input.addEventListener("change", () => change(input.checked));
    return row(null, help, input);
  };
  const group = document.createElement("div");
  group.id = "liquidGroup";
  const merge = checkbox("liquidMerge", "liquid-merge", (checked) => {
    $("p20").parentNode.style.display = checked ? "" : "none";
    editLiquid((settings) => { settings.merge = checked; });
  });
  const drops = document.createElement("span");
  drops.id = "mergeIcon";
  drops.className = "merge-icon";
  drops.setAttribute("aria-hidden", "true");
  drops.innerHTML = `<svg viewBox="0 0 26 16" width="24" height="16"><path d="${MERGE_FRAMES[0]}" fill="none" stroke="#6ca8ff" stroke-width="1.25" stroke-linejoin="round"/></svg>`;
  merge.insertBefore(drops, merge.lastChild);
  group.appendChild(merge);
  group.appendChild($("p20").parentNode);
  $("context").appendChild(group);

  const source = document.createElement("div");
  source.id = "sourceOverride";
  source.appendChild(checkbox("overrideOn", "source-override", (checked) => editOverride(0, [Number(checked)])));
  const fields = document.createElement("div");
  fields.id = "overrideFields";
  for (const [field, index, max, step] of OVERRIDE_FIELDS) {
    const input = document.createElement("input");
    const isTint = max === undefined;
    input.id = "override-" + field;
    input.className = isTint ? "hex" : "num";
    input.setAttribute("type", isTint ? "text" : "number");
    if (!isTint) {
      input.setAttribute("min", "0");
      input.setAttribute("max", String(max));
      input.setAttribute("step", String(step));
    }
    input.addEventListener("change", () => {
      if (isTint) {
        const hex = /^#?([0-9a-f]{2})([0-9a-f]{2})([0-9a-f]{2})$/i.exec(input.value.trim());
        if (!hex) return status("Colours are hex codes like #3388ff.");
        editOverride(index, hex.slice(1).map((v) => parseInt(v, 16) / 255));
      } else {
        const v = Number(input.value);
        if (Number.isFinite(v)) editOverride(index, [Math.max(0, Math.min(max, v))]);
      }
    });
    fields.appendChild(row(null, "source-" + field, input));
  }
  source.appendChild(fields);
  $("context").appendChild(source);
}

function explain(el, title, help) {
  if (!help) return;
  if (!el.getAttribute("title")) el.setAttribute("title", help);
  const show = () => {
    hovering = true;
    $("status").textContent = title + " · " + help;
    $("status").className = "status tip";
  };
  const hide = () => {
    hovering = false;
    $("status").textContent = lastStatus;
    $("status").className = "status";
  };
  el.addEventListener("mouseenter", show);
  el.addEventListener("mouseleave", () => { if (document.activeElement !== el) hide(); });
  el.addEventListener("focus", show);
  el.addEventListener("blur", hide);
  el.addEventListener("click", show);
}

// One compact line: label, then its controls.
function row(label, help, ...controls) {
  const entry = HELP[help];
  if (!entry) throw new Error("Missing help setting: " + help);
  label = label || entry.label;
  const r = document.createElement("div");
  r.className = "param";
  const l = document.createElement("span");
  l.className = "label";
  l.textContent = label;
  if (row.icon) l.insertBefore(iconEl(row.icon), l.firstChild);
  const dot = document.createElement("span");
  dot.className = "mod";
  l.appendChild(dot);
  r.appendChild(l);
  for (const c of controls) {
    if (["INPUT", "SELECT"].includes(c.tagName)) c.setAttribute("aria-label", label);
    r.appendChild(c);
  }
  r.appendChild(info(label, help, entry, (el, text) => explain(el, label, text)));
  return r;
}

function sliderRow([i, label, min, max, stepSize, help]) {
  const s = document.createElement("input");
  const [lo, hi, st] = curved(min, max) ? [0, 1, 0.001] : [min, max, stepSize];
  for (const [k, v] of [["type", "range"], ["id", "p" + i], ["min", lo], ["max", hi], ["step", st]]) s.setAttribute(k, String(v));
  s.className = "slider";
  s.addEventListener("input", () => setParam(i, fromSlider(Number(s.value), min, max, stepSize)));
  const r = row(help === "merge" ? "Merge distance" : null, help, s, numberBox(i, min, max));
  r.firstChild.addEventListener("dblclick", () => setParam(i, DEFAULTS[i]));
  return r;
}

function dialRow({ dial, label, help }) {
  const dialEl = document.createElement("div");
  dialEl.className = "dial";
  dialEl.innerHTML = `<div id="knob" class="knob"></div>`;
  const angleAt = (e) => {
    const r = dialEl.getBoundingClientRect();
    return Math.round((Math.atan2(e.clientX - (r.left + r.width / 2), -(e.clientY - (r.top + r.height / 2))) * 180) / Math.PI);
  };
  let dragging = false;
  dialEl.addEventListener("mousedown", (e) => { dragging = true; setParam(dial, angleAt(e)); });
  document.addEventListener("mousemove", (e) => dragging && setParam(dial, angleAt(e)));
  document.addEventListener("mouseup", () => (dragging = false));
  const gap = document.createElement("span");
  gap.className = "grow";
  return row(null, help, dialEl, gap, numberBox(dial, -180, 180));
}

function colorRow({ color, label, help }) {
  const box = document.createElement("span");
  box.className = "tintbox";
  box.innerHTML = `<span id="sw${color[0]}" class="swatch"></span><input id="hex${color[0]}" class="hex" type="text" value="#ffffff">`;
  box.querySelector("input").setAttribute("aria-label", HELP[help].label);
  box.querySelector("input").addEventListener("change", (e) => {
    const m = /^#?([0-9a-f]{6})$/i.exec(e.target.value.trim());
    if (!m) return status("Colours are hex codes like #3388ff.");
    color.forEach((idx, k) => (params[idx] = parseInt(m[1].slice(k * 2, k * 2 + 2), 16) / 255));
    showParams();
    applyParams();
  });
  return row(null, help, box);
}

function selectRow({ select: i, label, options, help }) {
  const sel = document.createElement("select");
  sel.className = "pick";
  sel.id = "s" + i;
  sel.innerHTML = options.map((o, k) => `<option value="${k}">${o}</option>`).join("");
  sel.addEventListener("change", () => {
    params[i] = Number(sel.value);
    showParams();
    applyParams();
  });
  return row(null, help, sel);
}

function formatsRow({ help }) {
  const sel = document.createElement("select");
  sel.className = "pick";
  sel.innerHTML = `<option value="">Choose…</option>` + FORMATS.map(([n, mm]) => `<option value="${mm}">${n}</option>`).join("");
  sel.addEventListener("change", () => {
    const doc = app.activeDocument;
    if (!sel.value || !doc) return;
    // The document width stands for the frame width: smaller formats → bigger grain.
    params[GRAIN_SIZE] = Math.round(Math.min(12, Math.max(0.5, (doc.width / Number(sel.value)) * GRAIN_MM)) * 10) / 10;
    if (params[GRAIN] <= 0) params[GRAIN] = 0.25;
    showParams();
    applyParams();
  });
  return row("Film size", help, sel);
}

function effectsRow() {
  const b = document.createElement("sp-button");
  b.id = "effects";
  b.setAttribute("variant", "secondary");
  b.setAttribute("size", "s");
  b.className = "wide";
  b.textContent = "Add strokes, glows & shadows…";
  b.addEventListener("click", editEffects);
  return row("Edge effects", "edge-effects", b);
}

function iconEl(name) {
  const s = document.createElement("span");
  s.className = "ico";
  s.innerHTML = icon(name, ICON_COLOR);
  return s;
}

// ---- Looks: built-in and saved looks as cards, one page at a time ----
let userLooks = [], lookPage = 0, activeLook = "";
const LOOKS_KEY = "sudoLiquidGlass.looks"; // pre-rename key: keeps everyone's saved looks
function loadUserLooks() {
  try {
    const list = JSON.parse(localStorage.getItem(LOOKS_KEY) || "[]");
    userLooks = Array.isArray(list) ? list.filter((l) => l && typeof l.name === "string" && pad(l.values)).map((l) => ({ name: l.name.slice(0, 40), values: pad(l.values) })) : [];
  } catch (e) {
    userLooks = []; // no storage (tests) or a damaged entry: start empty
  }
}
function saveUserLooks() {
  try {
    localStorage.setItem(LOOKS_KEY, JSON.stringify(userLooks));
  } catch (e) {
    log.error("Save user looks", e);
    status("Couldn't save your look: " + describe(e));
  }
  drawLooks();
}

// A real engine render of each look on a small, colourful test scene (lengths scaled down to the card size).
const thumbCache = new Map();
async function lookThumb(values, hero = false) {
  const key = values.join(",");
  if (!hero && thumbCache.has(key)) return thumbCache.get(key);
  const w = hero ? 288 : 120, h = hero ? 120 : 72;
  const bd = new Uint8Array(w * h * 4), mask = new Uint8Array(w * h);
  const blobs = [[0.22, 0.33, 0.21, [246, 128, 165]], [0.79, 0.73, 0.25, [255, 195, 113]], [0.62, 0.18, 0.25, [54, 160, 255]]];
  const radius = hero ? 24 : 12;
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const i = (y * w + x) * 4, t = (x + y) / (w + h);
      let c = [30 + 61 * t, 60 - 18 * t, 114 + 20 * t];
      for (const [bx, by, r, col] of blobs) if ((x - bx * w) ** 2 + (y - by * h) ** 2 < (r * h) ** 2) c = col;
      if (x % 7 === 0) c = c.map((v) => v + (255 - v) * 0.15);
      bd.set([c[0], c[1], c[2], 255], i);
      const dx = Math.max(0, Math.abs(x + 0.5 - w / 2) - (w * 0.31 - radius));
      const dy = Math.max(0, Math.abs(y + 0.5 - h / 2) - (h * 0.33 - radius));
      mask[y * w + x] = Math.round(255 * Math.min(1, Math.max(0, radius + 0.5 - Math.hypot(dx, dy))));
    }
  }
  const p = values.slice();
  p[3] = hero ? p[3] * 0.55 : 9;
  for (const i of [5, 14, 15, 19, 26]) p[i] *= 0.35;
  p[17] *= 0.5;
  p[31] = Math.min(p[31], 2);
  const out = renderEngine(p, bd, mask, w, h);
  const { rgb, tw, th } = previewPixels(bd, out, w, h);
  const img = await imaging.createImageDataFromBuffer(rgb, { width: tw, height: th, components: 3, chunky: true, colorSpace: "RGB" });
  try {
    const src = "data:image/jpeg;base64," + (await imaging.encodeImageData({ imageData: img, base64: true }));
    if (!hero) thumbCache.set(key, src);
    return src;
  } finally {
    img.dispose();
  }
}

let heroTimer, heroVersion = 0;
function updateHero() {
  if (!engine) return;
  const version = ++heroVersion;
  clearTimeout(heroTimer);
  heroTimer = setTimeout(async () => {
    try {
      const src = await lookThumb(params, true);
      if (version === heroVersion) $("heroImage").setAttribute("src", src);
    } catch (e) {
      log.error("Render panel preview", e);
    }
  }, 60);
}

function useLook(look) {
  flushParams();
  params = applyLook(params, look);
  activeLook = look.name;
  showParams();
  applyParams();
}

function lookCard(look, user) {
  const card = document.createElement("div");
  card.className = "card";
  card.setAttribute("data-name", look.name);
  const th = document.createElement("div");
  th.className = "thumb";
  card.appendChild(th);
  const name = document.createElement("span");
  name.className = "cname";
  name.textContent = look.name;
  card.appendChild(name);
  if (engine) lookThumb(look.values).then((src) => (th.innerHTML = `<img src="${src}" alt="">`)).catch((e) => log.error("Render look thumbnail", e));
  card.addEventListener("click", () => {
    log.breadcrumb(user ? "Apply saved look" : `Apply built-in look: ${look.name}`);
    useLook(look);
  });
  explain(card, look.name, user ? "Your saved look. Click to apply, then fine-tune it below. × deletes it."
    : "Click to apply, then fine-tune it with the sliders below. Edge width and merge stay as they are.");
  if (user) {
    const x = document.createElement("span");
    x.className = "x";
    x.textContent = "×";
    x.addEventListener("click", (e) => {
      e.stopPropagation();
      log.breadcrumb("Delete saved look");
      userLooks = userLooks.filter((l) => l !== look);
      saveUserLooks();
    });
    card.appendChild(x);
  }
  return card;
}

const PER_PAGE = 4;
function showLookPage(p) {
  const cards = Array.from($("strip").children), pages = Math.ceil(cards.length / PER_PAGE);
  lookPage = Math.max(0, Math.min(pages - 1, p));
  cards.forEach((c, i) => (c.style.display = Math.floor(i / PER_PAGE) === lookPage ? "flex" : "none"));
  $("prev").style.opacity = lookPage === 0 ? "0.2" : "1";
  $("next").style.opacity = lookPage >= pages - 1 ? "0.2" : "1";
  $("dots").innerHTML = pages > 1 ? Array.from({ length: pages }, (_, i) => `<span class="dot${i === lookPage ? " on" : ""}"></span>`).join("") : "";
}

function drawLooks() {
  const strip = $("strip");
  strip.innerHTML = "";
  for (const l of LOOKS) strip.appendChild(lookCard(l, false));
  for (const l of userLooks) strip.appendChild(lookCard(l, true));
  const add = document.createElement("div");
  add.className = "card add";
  add.innerHTML = `<div class="thumb plus">${icon("plus", ICON_COLOR)}</div><span class="cname">Save look</span>`;
  add.addEventListener("click", () => {
    $("saveBox").style.display = "flex";
    $("saveName").value = "";
    $("saveName").focus();
  });
  explain(add, "Save look", "Saves the current settings as your own look, for every document.");
  strip.appendChild(add);
  markLook();
  const on = Array.from(strip.children).findIndex((c) => c.className.includes(" on"));
  showLookPage(on >= 0 ? Math.floor(on / PER_PAGE) : lookPage);
}

function markLook() {
  activeLook = lookOf(params, LOOKS.concat(userLooks));
  for (const c of Array.from($("strip").children)) c.className = c.className.replace(" on", "") + (activeLook && c.getAttribute("data-name") === activeLook ? " on" : "");
}

function saveLook() {
  const name = $("saveName").value.trim();
  if (!name) return status("Type a name for your look first.");
  if (LOOKS.some((l) => l.name.toLowerCase() === name.toLowerCase())) return status(`"${name}" is a built-in look. Pick another name.`);
  log.breadcrumb("Save look");
  userLooks = userLooks.filter((l) => l.name !== name).concat({ name, values: params.slice() });
  $("saveBox").style.display = "none";
  saveUserLooks();
  status(`Saved your look "${name}".`);
}

function buildLooks() {
  $("prev").innerHTML = icon("left", ICON_COLOR);
  $("next").innerHTML = icon("right", ICON_COLOR);
  $("looksTitle").insertBefore(iconEl("presets"), $("looksTitle").firstChild);
  $("prev").addEventListener("click", () => showLookPage(lookPage - 1));
  $("next").addEventListener("click", () => showLookPage(lookPage + 1));
  $("resetLook").addEventListener("click", () => $("strip").firstChild.click());
  $("saveOk").addEventListener("click", saveLook);
  $("saveNo").addEventListener("click", () => ($("saveBox").style.display = "none"));
  $("saveName").addEventListener("keydown", (e) => e.key === "Enter" && saveLook());
  explain($("resetLook"), "Reset", "Back to the default Liquid Glass look.");
  loadUserLooks();
  drawLooks();
}

function appendRows(body, items) {
  for (const it of items) {
    row.icon = Array.isArray(it) ? it[6] : it.icon;
    body.appendChild(Array.isArray(it) ? sliderRow(it) : it.dial !== undefined ? dialRow(it) : it.color ? colorRow(it)
      : it.select !== undefined ? selectRow(it) : formatsRow(it));
    row.icon = null;
  }
}

function buildUI() {
  appendRows($("quick"), QUICK);
  const letters = row("Letters", "merge-text-letters", document.createTextNode("Separate"));
  letters.id = "letters";
  $("context").appendChild(letters);
  const more = $("moreFolders");
  $("more").insertBefore(disclosure("More", "", more, true), more);
  for (const group of GROUPS) {
    const folder = document.createElement("div");
    folder.className = "section";
    const body = document.createElement("div");
    if (group.title === "Shape") body.id = "shapeFolder";
    appendRows(body, group.items);
    if (group.title === "Effects") {
      for (const effect of EFFECTS) {
        const control = document.createElement("input");
        control.setAttribute("type", "checkbox");
        control.id = "t" + effect.toggle;
        control.addEventListener("change", () => setParam(effect.toggle, control.checked ? effect.on : 0));
        const id = effect.items.find((it) => Array.isArray(it) && it[0] === effect.toggle)[5];
        const head = row(effect.title, id, control);
        head.className = "param effect-head";
        body.appendChild(head);
        const rows = document.createElement("div");
        rows.id = "b" + effect.toggle;
        appendRows(rows, effect.items);
        body.appendChild(rows);
      }
      body.appendChild(effectsRow());
    }
    folder.appendChild(disclosure(group.title, icon(group.icon, ICON_COLOR), body));
    folder.appendChild(body);
    more.appendChild(folder);
  }
  buildLiquidControls();
  $("suggestion").addEventListener("click", () => useLook(suggestion));
  updateContext(null);
  $("make").addEventListener("click", makeGlass);
  $("refresh").addEventListener("click", () => run("Update Liquid Glass"));
  explain($("refresh"), "Refresh", "Re-renders every glass now. Use it after painting with a brush, which Photoshop doesn't report.");
  $("refresh").insertBefore(iconEl("refresh"), $("refresh").firstChild);
  $("helpIcon").innerHTML = infoIcon;
  explain($("liveBox"), "Live updates", "When on, the glass redraws by itself whenever you change anything in the document.");
  buildBrand();
  buildLooks();
  showParams();
}

// Brand: version, About page and links.
const LINKS = {
  linkedin: "https://www.linkedin.com/in/cgsudo/",
  github: "https://github.com/CGSudo/liquid-glass-for-adobe",
  issues: "https://github.com/CGSudo/liquid-glass-for-adobe/issues",
};
function buildBrand() {
  if (log.version !== "unknown") {
    const v = "v" + log.version;
    $("version").textContent = v;
    $("footVersion").textContent = v;
  }
  const about = (on) => {
    $("about").style.display = on ? "block" : "none";
    $("panelBody").style.display = on ? "none" : "block";
    updateMergeMotion();
  };
  $("infoBtn").innerHTML = infoIcon;
  $("infoBtn").addEventListener("click", () => about($("about").style.display === "none"));
  $("back").addEventListener("click", () => about(false));
  const open = async (url) => {
    try {
      const error = await shell.openExternal(url, "Open the Liquid Glass project or its creator's profile in your browser.");
      if (error) throw new Error(error);
    } catch (e) {
      log.error("Open brand link", e);
      status("Couldn't open the link: " + describe(e));
    }
  };
  for (const key of Object.keys(LINKS)) $(key).addEventListener("click", () => open(LINKS[key]));
  $("brandLink").addEventListener("click", () => open(LINKS.linkedin));
  $("creditGithub").addEventListener("click", () => open(LINKS.github));
  $("creditLinkedin").addEventListener("click", () => open(LINKS.linkedin));
  explain($("brandLink"), "CGSudo", "Click to visit the maker on LinkedIn.");
  explain($("infoBtn"), "About", "About Liquid Glass for Adobe, updates and help.");
  lastStatus = $("status").textContent;
}

buildUI();
const hidePanel = () => { panelVisible = false; updateMergeMotion(); };
entrypoints.setup({ panels: { glassPanel: {
  show() { panelVisible = true; updateMergeMotion(); },
  hide: hidePanel,
  destroy: hidePanel,
} } });
if (reducedMotion?.addEventListener) reducedMotion.addEventListener("change", updateMergeMotion);
else reducedMotion?.addListener?.(updateMergeMotion);
try {
  engine = callEngine("Load glass engine", loadEngine);
  drawLooks(); // again, now with engine-rendered thumbnails
  updateHero();
} catch (e) {
  engineError = describe(e);
  status("Engine failed to load: " + engineError);
}
action.addNotificationListener(["select"], syncFromSelection);
syncFromSelection();
setInterval(poll, 300);
