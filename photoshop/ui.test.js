// Panel test: node photoshop/ui.test.js (needs `npm install` once for jsdom). Loads the panel in jsdom with a fake Photoshop: UI builds, About page, glass layer layouts, selection hand-off.
const assert = require("assert");
const fs = require("fs");
const path = require("path");
const { JSDOM } = require("jsdom");
const { execFileSync } = require("node:child_process");
const help = require("./help.js");
execFileSync(process.execPath, [path.join(__dirname, "gen_help.js"), "--check"], { stdio: "inherit" });
// Photoshop looks for name@1x.png / name@2x.png; without the suffix it shows the dummy icon (Adobe rejected a build for this).
const manifest = JSON.parse(fs.readFileSync(path.join(__dirname, "manifest.json"), "utf8"));
assert(manifest.requiredPermissions.launchProcess.schemes.includes("https"));
for (const [id, entry] of Object.entries(help)) {
  assert(entry.text && entry.tip && `${entry.text} ${entry.tip}`.length <= 140, `short, complete help for ${id}`);
}
for (const ic of [...manifest.icons, ...manifest.entrypoints.flatMap((e) => e.icons)]) for (const s of ic.scale) {
  const png = fs.readFileSync(path.join(__dirname, ic.path.replace(".png", `@${s}x.png`)));
  assert.deepStrictEqual([png.readUInt32BE(16), png.readUInt32BE(20)], [ic.width * s, ic.height * s], `${ic.path} @${s}x size`);
}
// Wide sliders use a square-root scale; amounts (0..1) stay linear.
const looksApi = require("./looks.js");
assert.strictEqual(looksApi.fromSlider(0.5, 0, 200, 1), 50);
assert.strictEqual(looksApi.toSlider(50, 0, 200), 0.5);
assert.strictEqual(looksApi.fromSlider(0.3, 0, 1, 0.01), 0.3);
// Icons carry their paint on every shape (UXP does not inherit it from <svg>).
assert.match(looksApi.icon("frost", "#fff"), /^<svg[^>]*><path fill="none" stroke="#fff"/);
const ps = __dirname;
const html = fs.readFileSync(path.join(ps, "index.html"), "utf8").replace(/<script.*<\/script>/, "");
const panelScript = fs.readFileSync(path.join(ps, "index.js"), "utf8");
assert.doesNotMatch(html + panelScript + fs.readFileSync(path.join(ps, "panel.js"), "utf8"),
  /backdrop-?filter/i, "Photoshop UXP must render its preview without backdrop-filter");
const win = new JSDOM(html, { runScripts: "outside-only", url: "https://panel.test/" }).window;
const calls = [];
const hostControl = {
  suspendHistory: async () => "suspension",
  resumeHistory: async (h, commit) => calls.push(["resumeHistory", h, commit]),
};
const fakePS = {
  app: { activeDocument: null },
  core: { executeAsModal: async (f) => f({ hostControl }), showAlert: (m) => calls.push(["alert", m]) },
  action: { addNotificationListener() {}, batchPlay: async (d) => (calls.push(["batchPlay", d]), d.map(() => ({}))) },
  imaging: {
    createImageDataFromBuffer: async () => ({ dispose() {} }),
    encodeImageData: async () => "",
  },
  constants: { LayerKind: { NORMAL: "pixel" }, ElementPlacement: {}, DocumentMode: { RGB: "RGB" } },
};
function folder() {
  const entries = new Map();
  return {
    entries,
    getEntries: async () => [...entries.values()],
    async createFile(name) {
      return {
        name, isFile: true, text: "",
        async write(data, { append } = {}) {
          this.text = append ? this.text + data : data;
          entries.set(this.name, this);
        },
        async getMetadata() { return { size: Buffer.byteLength(this.text) }; },
        async read() { return this.text; },
        async delete() { entries.delete(this.name); },
      };
    },
    async createFolder(name) {
      const entry = { ...folder(), name };
      entries.set(name, entry);
      return entry;
    },
    async renameEntry(entry, name, { overwrite }) {
      assert(overwrite || !entries.has(name));
      entries.delete(entry.name);
      entry.name = name;
      entries.set(name, entry);
    },
  };
}
const data = folder();
const opened = [];
const modules = new Map();
const intervals = new Map();
const consoleLines = [];
let panelHooks;
const motionPreference = { matches: false, addEventListener: (type, fn) => { motionPreference[type] = fn; } };
win.matchMedia = (query) => {
  assert.strictEqual(query, "(prefers-reduced-motion: reduce)");
  return motionPreference;
};
let fileAPI = { localFileSystem: { getDataFolder: async () => data } };
win.console.log = (line) => consoleLines.push(line);
win.require = (m) => {
  if (m === "photoshop") return fakePS;
  if (m === "uxp") return {
    host: { version: "27.0.1" }, storage: fileAPI,
    entrypoints: { setup: ({ panels }) => { panelHooks = panels.glassPanel; } },
    shell: { openExternal: async (url, consent) => { assert(consent); opened.push(url); return ""; } },
  };
  if (m === "os") return { platform: () => "win32", release: () => "10.0.26100" };
  if (m === "fs") return { readFileSync: (p, o) => fs.readFileSync(p.replace("plugin:/", ps + "/"), o && o.encoding) };
  if (m.startsWith("./")) {
    if (modules.has(m)) return modules.get(m);
    const mod = { exports: {} };
    new win.Function("module", "exports", "require", fs.readFileSync(path.join(ps, m), "utf8"))(mod, mod.exports, win.require);
    modules.set(m, mod.exports);
    return mod.exports;
  }
  throw new Error("no module " + m);
};
win.setInterval = (fn, ms) => { intervals.set(ms, fn); return ms; };
win.clearInterval = (id) => intervals.delete(id);
win.eval(panelScript + "\n;window.T = (s) => eval(s);");
const $ = (id) => win.document.getElementById(id);
const click = (el) => el.dispatchEvent(new win.Event("click"));

// Panel and brand.
assert($("heroImage").alt, "preview is labelled");
assert.deepStrictEqual([...$("panelBody").children].map((el) => el.id || el.className),
  ["hero", "presets", "quick", "context", "more"]);
assert.deepStrictEqual([...$("quick").querySelectorAll('input[type="range"]')].map((el) => el.id),
  ["p5", "p2", "p3", "p1"], "Frost, Lens, Edge width and Shine are the four primary sliders");
assert.strictEqual($("mark").getAttribute("src"), "logo-mark.svg", "approved A·Merge mark shown");
assert.strictEqual($("footVersion").textContent, "v0.8.0");
assert.strictEqual(win.document.querySelector("footer.credit span").textContent, "by CG Sudo");
for (const id of ["creditGithub", "creditLinkedin"]) {
  assert($(id).getAttribute("aria-label"));
  assert($(id).querySelector('svg[aria-hidden="true"] path[stroke]'));
  click($(id));
}
for (const row of $("panelBody").querySelectorAll(".param")) {
  const buttons = row.querySelectorAll("button.row-info");
  assert.strictEqual(buttons.length, 1, "one help button for " + row.firstChild.textContent);
  const button = buttons[0];
  const id = button.getAttribute("data-setting");
  assert(help[id]?.text, "missing help for " + id);
  assert(button.querySelector('svg[aria-hidden="true"]'), "help uses an inline icon");
  assert(button.getAttribute("aria-label").startsWith("Help for "));
  for (const event of ["mouseenter", "focus", "click"]) {
    button.dispatchEvent(new win.Event(event));
    assert($("status").textContent.endsWith(help[id].text), id + " help on " + event);
    button.dispatchEvent(new win.Event("blur"));
  }
}
// The Illustrator WebView routes even older host-provided entries to the shared copy.
win.LiquidGlassHelp = help;
win.require("./panel.js").info("Merge distance", "merge", { text: "Old host copy" }, (button, text) => {
  assert.strictEqual(text, help.merge.text);
  assert.strictEqual(button.title, `${help.merge.text} ${help.merge.tip}`);
});
delete win.LiquidGlassHelp;
click($("brandLink"));
click($("infoBtn"));
assert.strictEqual($("about").style.display, "block");
assert.strictEqual($("panelBody").style.display, "none");
assert.notStrictEqual($("linkedin").style.display, "none");
click($("github")); click($("linkedin"));
click($("back"));
assert.strictEqual($("about").style.display, "none");
assert.strictEqual($("panelBody").style.display, "block");

// More shows the collapsed folders on launch, and each folder opens independently.
const more = $("more").firstElementChild;
const folders = [...$("moreFolders").children];
assert.strictEqual(more.lastElementChild.textContent, "More");
assert.deepStrictEqual(folders.map((s) => s.firstElementChild.lastElementChild.textContent),
  ["Shape", "Light", "Colour", "Effects", "Advanced"]);
assert.strictEqual(more.getAttribute("aria-expanded"), "true");
assert.strictEqual($("moreFolders").style.display, "block");
for (const [button, body] of folders.map((s) => [...s.children])) {
  assert.strictEqual(button.getAttribute("aria-expanded"), "false");
  assert.strictEqual(body.style.display, "none");
}
click(more);
assert.strictEqual(more.getAttribute("aria-expanded"), "false");
assert.strictEqual($("moreFolders").style.display, "none");
click(more);
assert.strictEqual(more.getAttribute("aria-expanded"), "true");
assert.strictEqual($("moreFolders").style.display, "block");
const adv = folders.at(-1);
const advBody = adv.children[1];
assert.strictEqual(advBody.style.display, "none", "Advanced starts closed");
click(adv.children[0]);
assert.strictEqual(advBody.style.display, "block");
for (const i of [21, 22, 23, 24, 25, 26, 31, 32, 33, 35]) assert($("p" + i) && $("n" + i), "control " + i);

// A changed setting is marked; double-clicking its name resets it to the default.
win.T("setParam(5, 40)");
assert.strictEqual($("p5").parentNode.className, "param changed");
$("p5").parentNode.firstChild.dispatchEvent(new win.Event("dblclick"));
assert.strictEqual($("p5").parentNode.className, "param");
assert.strictEqual($("n5").value, "4");
win.T("clearTimeout(timer)"); // no document here: skip the pending apply
for (const i of [30, 34]) assert($("s" + i), "select " + i);
assert($("t13") && $("t31"), "shadow and stroke toggles");
assert.strictEqual($("p33").parentNode.style.display, "none", "gradient-only rows hidden for a solid stroke");
assert.strictEqual($("n23").value, "1.5");

// Looks: built-in cards plus "Save look", four to a page.
const cards = () => [...$("strip").children];
assert.strictEqual(cards().length, 13);
assert.strictEqual(cards().filter((c) => c.style.display !== "none").length, 4, "one page of four");
win.T("params[3] = 77");
click(cards()[2]); // Frosted
assert.strictEqual(win.T("params[5]"), 24, "look applied");
assert.strictEqual(win.T("params[3]"), 77, "looks keep the edge width");
assert(cards()[2].className.includes(" on"), "applied look is marked");
click($("next"));
assert.strictEqual(cards()[4].style.display, "flex", "next page shows the fifth card");
$("saveName").value = "Mine";
click($("saveOk"));
assert.strictEqual(cards().length, 14, "saved look added");
assert.strictEqual(cards()[12].getAttribute("data-name"), "Mine");
// A glass saved by 0.5.x (21 values) loads with the new settings at their defaults.
const old21 = win.T("decodeName(\"◆glass[-45,0.6,80,16,20,4,30,0.06,1.2,1,1,1,0,0.25,24,8,0,1.5,0,40,24]\").p");
assert.strictEqual(JSON.stringify(old21.slice(21)), "[0,0.9,1.5,1,0,12,1,1,1,0,0,1,0.2,0,-45,1,1,1,1,1,1,0.85,0.35,24,0.4,0,0,0,10,1,1,1,1,1,1,0,0,24,0,0,135]");
for (const length of [16, 21, 25, 30, 42, 48, 62]) {
  const settings = win.T(`decodeName(TAG + JSON.stringify(DEFAULTS.slice(0, ${length})))`);
  assert.deepStrictEqual([...settings.p], [...looksApi.DEFAULTS]);
  assert.strictEqual(settings.merge, undefined);
  assert.deepStrictEqual(Object.keys(settings.overrides), []);
}
// Photoshop layer collections throw on symbol keys other than the iterator (that broke concat in 0.5.3).
const PSList = (arr) => new Proxy(arr, { get(o, k) { if (typeof k === "symbol" && k !== Symbol.iterator) throw new TypeError("Cannot convert a Symbol value to a string"); return o[k]; } });
assert.throws(() => [].concat(PSList([1])), /Symbol/, "fake reproduces the Photoshop failure");
// Layer layouts: new (engine layers in the locked folder) and old (engine layers loose in the group).
const L = (name, id, extra = {}) => ({ name, id, kind: "solidColor", ...extra });
const shapeA = L("Rectangle 1", 1), shapeB = L("Ellipse 1", 2);
const render = L("◆glass[-45,0.6,80,16,20,4,30,0.06,1.2,1,1,1,0,0.25,24,8,0,1.5,0,40,24]", 3, { kind: "pixel" });
const under = L("◆shadow", 4, { kind: "pixel" });
const box = L("◆ glass render (automatic)", 5, { kind: "group", layers: PSList([render, under]) });
const group = L("Liquid Glass", 6, { kind: "group", layers: PSList([shapeA, shapeB, box]) });
for (const l of [shapeA, shapeB, box]) l.parent = group;
render.parent = under.parent = box;
win.__group = group;
const g = win.T("glassParts(window.__group)");
assert(g && g.box === box && g.render === render && g.under === under);
assert.deepStrictEqual(g.sources.map((s) => s.name), ["Rectangle 1", "Ellipse 1"], "only the user's shapes are sources");
win.__render = render;
assert.strictEqual(win.T("glassOf(window.__render)").group, group, "engine layer inside the folder belongs to the glass");
assert.strictEqual(win.T("allGlass([window.__group])").length, 1, "the folder itself is not mistaken for a glass");
const old = L("Old Glass", 7, { kind: "group", layers: PSList([L("◆glass[1]", 8, { kind: "pixel" }), L("◆shadow", 9, { kind: "pixel" }), L("Shape", 10, { kind: "text" })]) });
win.__old = old;
const og = win.T("glassParts(window.__old)");
assert(og && !og.box && og.sources.length === 1, "pre-0.5.1 layout still recognised, packed on next render");

// Context surfaces relevant rows and keeps suggestions opt-in.
const mergeRow = $("p20").parentNode;
assert.strictEqual($("letters").style.display, "none");
assert.strictEqual($("liquidGroup").style.display, "none");
win.T("updateContext({id: 99}, glassParts(window.__old))");
assert.notStrictEqual($("letters").style.display, "none");
assert.strictEqual($("liquidGroup").style.display, "none");
const beforeSuggestion = win.T("params.join(',')");
win.T("backdropSample = {doc: 99, group: window.__group.id, masks: 2, rgb: [255, 255, 255]}; updateContext({id: 99}, glassParts(window.__group))");
assert.strictEqual($("letters").style.display, "none");
assert.notStrictEqual($("liquidGroup").style.display, "none");
assert.strictEqual(mergeRow.parentNode, $("liquidGroup"));
assert.strictEqual($("p20").getAttribute("aria-label"), "Merge distance");
assert($("liquidMerge").checked);
assert.strictEqual($("suggestion").textContent, "Try Smoked");
assert.strictEqual(win.T("params.join(',')"), beforeSuggestion);
const drops = $("mergeIcon").querySelector("path");
const separated = drops.getAttribute("d");
assert.strictEqual($("mergeIcon").getAttribute("aria-hidden"), "true");
assert(!intervals.has(750), "animation waits for Photoshop to show the panel");
panelHooks.show();
const frame = intervals.get(750);
frame();
const approaching = drops.getAttribute("d");
assert.notStrictEqual(approaching, separated);
frame();
assert.notStrictEqual(drops.getAttribute("d"), approaching);
assert.notStrictEqual(drops.getAttribute("d"), separated);
frame();
assert.strictEqual(drops.getAttribute("d"), approaching);
frame();
assert.strictEqual(drops.getAttribute("d"), separated);
panelHooks.hide();
assert(!intervals.has(750), "hidden panel clears the animation timer");
panelHooks.show();
click($("infoBtn"));
assert(!intervals.has(750), "About hides the merge control");
click($("back"));
assert(intervals.has(750));
motionPreference.matches = true;
motionPreference.change();
assert(!intervals.has(750), "reduced motion stops the animation");
assert.strictEqual(drops.getAttribute("d"), separated);
motionPreference.matches = false;
motionPreference.change();
assert(intervals.has(750));
panelHooks.destroy();
assert(!intervals.has(750), "destroy clears the animation timer");
panelHooks.show();
win.T("backdropSample = null; updateContext(null)");
assert.strictEqual($("liquidGroup").style.display, "none");
assert(!intervals.has(750), "animation stops when the merge control is unavailable");

// Text layers count as glass sources; preview composites backdrop, shadow and glass.
win.__t = { kind: "text" };
assert.strictEqual(win.T("isText(window.__t)"), true);
win.__px = { bd: new Uint8Array(400 * 4).fill(255), out: { under: new Uint8Array(400 * 4), glass: new Uint8Array(400 * 4).map((_, i) => (i % 4 === 0 || i % 4 === 3 ? 255 : 0)) } };
const pv = win.T("previewPixels(window.__px.bd, window.__px.out, 20, 20)");
assert.strictEqual(pv.tw, 20);
assert.deepStrictEqual([...pv.rgb.slice(0, 3)], [255, 0, 0], "glass over white shows the glass colour");
assert.strictEqual(win.T("previewPixels(new Uint8Array(4000*10*4), {under:new Uint8Array(4000*10*4),glass:new Uint8Array(4000*10*4)}, 4000, 10)").tw, 320, "wide renders are scaled to 320 px");
// Clicking the glass on canvas (engine layer selected) hands the selection to the shapes.
fakePS.app.activeDocument = { activeLayers: [render], layers: [group] };
const tick = () => new Promise((resolve) => setImmediate(resolve));
async function testAsync() {
  calls.length = 0;
  win.T("syncFromSelection()");
  await tick();
  const sel = calls.find((c) => c[0] === "batchPlay");
  assert(sel, "selection redirected");
  assert.deepStrictEqual(sel[1].map((d) => d._target[0]._id), [1, 2]);
  assert(!sel[1][0].selectionModifier && sel[1][1].selectionModifier, "first replaces, second adds to selection");
  // Selecting a shape directly leaves the selection alone.
  fakePS.app.activeDocument = { activeLayers: [shapeA], layers: [group] };
  calls.length = 0;
  win.T("syncFromSelection()");
  await tick();
  assert.strictEqual(calls.filter((c) => c[0] === "batchPlay").length, 0);
  assert.notStrictEqual($("sourceOverride").style.display, "none");
  const github = "https://github.com/CGSudo/liquid-glass-for-adobe";
  const linkedin = "https://www.linkedin.com/in/cgsudo/";
  assert.deepStrictEqual(opened, [github, linkedin, linkedin, github, linkedin]);

  const originalName = render.name;
  win.localStorage.setItem("sudoLiquidGlass.logLevel", "warn");
  const testBounds = { left: 1, top: 1, right: 3, bottom: 3 };
  shapeA.bounds = shapeB.bounds = testBounds;
  Object.assign(fakePS.app.activeDocument, { id: 99, width: 12, height: 12, activeHistoryState: { id: 1 } });
  fakePS.imaging.getPixels = async () => ({
    imageData: { width: 2, height: 2, components: 4, getData: async () => new Uint8Array(16).fill(255), dispose() {} },
    sourceBounds: testBounds,
  });
  fakePS.imaging.putPixels = async () => {};
  const renders = [];
  win.recordRender = (p) => renders.push([p[20], p[5]]);
  win.T('window.realEngine = engine; engine = {kind: "test", render(p, ...args) { window.recordRender(p); return window.realEngine.render(p, ...args); }}');
  const change = async (id, value) => {
    const input = $(id);
    if (input.type === "checkbox") input.checked = value;
    else input.value = value;
    input.dispatchEvent(new win.Event("change"));
    await tick();
    assert(!calls.some(([name]) => name === "alert"));
  };
  const settings = () => win.T("decodeName(window.__render.name)");
  await change("liquidMerge", false);
  assert.strictEqual(settings().merge, false);
  assert.strictEqual(settings().p[20], 24);
  assert.strictEqual(renders.at(-1)[0], 0);
  await change("liquidMerge", true);
  assert.strictEqual(renders.at(-1)[0], 24);
  await change("overrideOn", true);
  await change("override-frost", 37);
  await change("override-tint-colour", "#0080ff");
  assert.deepStrictEqual([...settings().overrides[1]], [1, 0, 80, 37, 0, 0.502, 1, 0]);
  assert.deepStrictEqual(renders.at(-1), [24, 37]);
  fakePS.app.activeDocument.activeLayers = [shapeB];
  win.T("syncFromSelection()");
  assert(!$("overrideOn").checked);
  await change("overrideOn", true);
  await change("override-bulge", 0.7);
  group.layers = PSList([shapeB, shapeA, box]);
  fakePS.app.activeDocument.activeLayers = [shapeA];
  win.T("syncFromSelection()");
  assert.strictEqual($("override-frost").value, "37");
  await change("overrideOn", false);
  assert.deepStrictEqual([...settings().overrides[1]].slice(0, 4), [0, 0, 80, 37]);
  assert.strictEqual(settings().overrides[2][1], 0.7);
  assert.strictEqual(settings().p.length, 62);
  fakePS.app.activeDocument.activeLayers = [shapeA, shapeB];
  win.T("syncFromSelection()");
  assert.strictEqual($("sourceOverride").style.display, "none");
  group.layers = PSList([shapeA, shapeB, box]);
  render.name = originalName;
  win.T("engine = window.realEngine");
  win.localStorage.removeItem("sudoLiquidGlass.logLevel");

  const log = win.require("./log.js");
  const current = () => data.entries.get("ps.log").text;
  const reports = () => [...data.entries.get("crashes").entries.values()].map((file) => file.text);
  log.write("info", "panel ready");
  log.write("debug", "filtered by default");
  assert(!data.entries.has("ps.log"), "ordinary log writes are buffered");
  await intervals.get(2000)();
  assert.match(current(), /^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{3}Z PS info v0\.8\.0 panel ready\n$/);
  win.localStorage.setItem("sudoLiquidGlass.logLevel", "warn");
  log.write("info", "filtered at warn");
  log.write("warn", "warning visible");
  const hide = new win.Event("uxpcommand");
  hide.commandId = "uxphidepanel";
  win.document.dispatchEvent(hide);
  await log.flush();
  assert.match(current(), / PS warn v0\.8\.0 warning visible\n/);
  assert(!current().includes("filtered"));

  win.localStorage.setItem("sudoLiquidGlass.logLevel", "debug");
  for (let i = 0; i < 66; i++) log.breadcrumb("test step " + i);
  log.error("Test report", new Error("ring test"));
  await log.flush();
  assert.match(current(), / PS debug v0\.8\.0 test step 65\n/);
  assert.deepStrictEqual([...reports()[0].matchAll(/test step (\d+)/g)].map((m) => Number(m[1])),
    Array.from({ length: 64 }, (_, i) => i + 2));

  const archived = "a".repeat(1024 * 1024 - 60);
  data.entries.get("ps.log").text = archived;
  log.write("info", "é".repeat(12));
  await log.flush();
  assert.strictEqual(data.entries.get("ps.1.log").text, archived);
  assert.match(current(), / PS info v0\.8\.0 é{12}\n$/);
  for (let i = 0; i < 12; i++) log.error("Retention", new Error("failure " + i));
  await log.flush();
  assert.strictEqual(reports().length, 10);
  assert.match(reports()[0], /failure 2\b/);
  assert.match(reports().at(-1), /failure 11\b/);
  win.localStorage.removeItem("sudoLiquidGlass.logLevel");

  // Exercise the modal render with a resolved Photoshop error followed by an engine trap.
  const bounds = { left: 0, top: 0, right: 2, bottom: 2 };
  shapeA.bounds = shapeB.bounds = bounds;
  fakePS.app.activeDocument = { id: 99, width: 12, height: 12, activeLayers: [shapeA], layers: PSList([group]), activeHistoryState: { id: 1 } };
  fakePS.action.batchPlay = async (d) => d.map(() => ({ _obj: "Error", result: -25920, message: "Vector mask unavailable" }));
  fakePS.imaging.getPixels = async () => ({
    imageData: { width: 2, height: 2, components: 4, getData: async () => new Uint8Array(16).fill(255), dispose() {} },
    sourceBounds: bounds,
  });
  win.T('engine = { kind: "wasm", render() { throw new WebAssembly.RuntimeError("unreachable"); } }');
  await win.T('run("Update Liquid Glass")');
  await log.flush();
  const batchError = reports().find((report) => /Photoshop code -25920/.test(report));
  assert.match(batchError, /batchPlay get vector mask \(get\) layers \[1\/solidColor\]/);
  const renderError = reports().at(-1);
  assert.match(renderError, /PS error v0\.8\.0 wasm render params=62 w=12 h=12: unreachable/);
  assert.match(renderError, /Photoshop: 27\.0\.1\nPlugin: 0\.8\.0\nOS: win32 10\.0\.26100/);
  assert.match(renderError, /Stack:\nRuntimeError: unreachable/);
  assert.match(renderError, /Breadcrumbs \(oldest first\):[\s\S]*glass count=1[\s\S]*suspendHistory read outlines and backdrop[\s\S]*resumeHistory roll back outline and backdrop read commit=false/);
  assert(!renderError.includes("Rectangle 1"));
  assert(calls.some(([name, , commit]) => name === "resumeHistory" && commit === false));
  assert(calls.some(([name]) => name === "alert"));
  hostControl.resumeHistory = async () => { throw new Error("rollback failed"); };
  await win.T('run("Update Liquid Glass")');
  await log.flush();
  assert.match(reports().at(-1), /resumeHistory roll back outline and backdrop read commit=false: rollback failed/);

  win.dispatchEvent(new win.ErrorEvent("error", { error: new Error("event failed") }));
  const rejection = new win.Event("unhandledrejection");
  rejection.reason = "promise failed";
  win.dispatchEvent(rejection);
  await log.flush();
  assert.match(reports().at(-2), /Window error: event failed/);
  assert.match(reports().at(-1), /Unhandled rejection: promise failed/);

  // A panel that never closed (native Photoshop crash) is reported on the next start with its last steps.
  assert(data.entries.has("session.open"), "an open session is marked on disk");
  log.breadcrumb("last step before crash");
  await log.flush();
  assert.match(data.entries.get("steps.txt").text, /last step before crash\n$/);
  modules.delete("./log.js");
  const restarted = win.require("./log.js");
  await restarted.flush();
  const previous = reports().find((report) => /Previous session ended unexpectedly/.test(report));
  assert.match(previous, /Last steps before it ended[\s\S]*last step before crash/);
  assert.match(current(), /PS error v0\.8\.0 previous session ended without closing the panel/);
  await restarted.endSession();
  assert(!data.entries.has("session.open"), "a clean close removes the marker");

  modules.delete("./log.js");
  fileAPI = undefined;
  const fallback = win.require("./log.js");
  fallback.breadcrumb("before fallback");
  fallback.error("No file API", new Error("still reported"));
  assert(consoleLines.some((line) => line.includes("No file API: still reported") && line.includes("before fallback")));
  win.close();
  console.log("ui and diagnostics ok");
}
testAsync().catch((e) => {
  console.error(e);
  win.close();
  process.exitCode = 1;
});
