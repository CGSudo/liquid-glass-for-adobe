// Node check that the wasm bridge renders and matches expectations: node photoshop/engine.test.js
const assert = require("assert");
const fs = require("fs");
const path = require("path");
const { createWasmEngine } = require("./engine.js");
const { DEFAULTS } = require("./looks.js");
const { renderLiquid } = require("./liquid.js");

const eng = createWasmEngine(fs.readFileSync(path.join(__dirname, "glass_core.wasm")));
const w = 64, h = 64;
const bd = new Uint8Array(w * h * 4).map((_, i) => (i % 4 === 3 ? 255 : (i * 7) % 256));
const disk = (cx, r) => new Uint8Array(w * h).map((_, i) => (Math.hypot((i % w) - cx, Math.floor(i / w) - 32) < r ? 255 : 0));
// Neutral params: no lens, frost, light, tone, shadow, grain, dim -> interior passes through untouched.
const extrasOff = [0, 10, 1, 1, 1, 1, 1, 1, 0, 0, 24, 0, 0, 135];
const neutral = new Float32Array([-45, 0, 0, 16, 0, 0, 30, 0, 1, 1, 1, 1, 0, 0, 24, 8, 0, 1.5, 0, 40, 0, 0.32, 1.2, 1.5, 1, 0, 12, 1, 1, 1, 0, 0, 1, 0.2, 0, -45, 1, 1, 1, 1, 1, 1, 0, 0.5, 18, 0, 0, 0, ...extrasOff]);
const { glass, under } = eng.render(neutral, bd, disk(32, 24), w, h);
const c = (32 * w + 32) * 4;
assert.deepStrictEqual([...glass.slice(c, c + 4)], [bd[c], bd[c + 1], bd[c + 2], 255]);
assert.strictEqual(glass[3], 0);
assert.strictEqual(under.length, w * h * 4);
const defaultMask = disk(32, 24);
const defaults = Float32Array.from(DEFAULTS);
const flatBackdrop = new Uint8Array(w * h * 4).fill(96);
const fresh = eng.render(defaults, flatBackdrop, defaultMask, w, h);
defaults[42] = defaults[45] = 0;
const withoutEdgeLight = eng.render(defaults, flatBackdrop, defaultMask, w, h).glass;
assert.ok(fresh.glass.some((v, i) => i % 4 !== 3 && v > withoutEdgeLight[i]), "default edge light brightens the glass");
assert.ok(defaultMask.every((v, i) => fresh.glass[i * 4 + 3] === v), "default glass keeps the shape alpha");
assert.ok(fresh.under.every((v) => v === 0), "fresh glass has no shadow or dim halo");
// An outdated caller with too few settings is refused instead of reading past its buffer.
assert.throws(() => eng.render(neutral.slice(0, 48), bd, disk(32, 24), w, h), /expected 62 settings/);

// Two disks 4 px apart: with merge the gap at x=32 is filled by glass, without it stays empty.
const two = new Uint8Array(2 * w * h);
two.set(disk(17, 13), 0);
two.set(disk(47, 13), w * h);
const gap = (32 * w + 32) * 4 + 3;
assert.strictEqual(eng.render(neutral, bd, two, w, h).glass[gap], 0);
const merged = Float32Array.from(neutral);
merged[20] = 24;
assert.strictEqual(eng.render(merged, bd, two, w, h).glass[gap], 255);
merged[13] = 0.5;
const base = eng.render(merged, bd, two, w, h);
const tinted = merged.slice();
tinted.set([1, 0, 0, 1], 9);
const red = eng.render(tinted, bd, two, w, h);
const left = (32 * w + 17) * 4, right = (32 * w + 47) * 4;
const render = (...args) => eng.render(...args);
const mixed = renderLiquid(render, merged, bd, two, [[1, 0, 0, 0, 1, 0, 0, 1]], w, h);
assert.deepStrictEqual(mixed.glass.slice(left, left + 4), red.glass.slice(left, left + 4));
assert.deepStrictEqual(mixed.glass.slice(right, right + 4), base.glass.slice(right, right + 4));
assert.deepStrictEqual([...mixed.glass.slice(gap - 3, gap)], [gap - 3, gap - 2, gap - 1].map((c) =>
  Math.round((base.glass[c] + red.glass[c]) / 2)));
assert.deepStrictEqual(mixed.glass.filter((_, i) => i % 4 === 3), base.glass.filter((_, i) => i % 4 === 3));
assert.deepStrictEqual(mixed.under, base.under);
let passes = 0;
renderLiquid((...args) => { passes++; return render(...args); }, merged, bd, two, [[0]], w, h);
assert.strictEqual(passes, 1);

// Vector fill: a triangle, not its bounding box.
const tri = eng.fill(new Float32Array([0, 1, 3, 10, 10, 50, 10, 10, 50]), w, h);
assert.strictEqual(tri[15 * w + 15], 255);
assert.strictEqual(tri[45 * w + 45], 0, "box corner outside the triangle stays empty");
assert.throws(() => eng.fill(new Float32Array([0, 1, 9, 1]), w, h), /path fill error/);

const t = Date.now();
const big = 1000;
const r = eng.render(new Float32Array([-45, 0.6, 80, 16, 20, 4, 30, 0.06, 1.2, 1, 1, 1, 0, 0.25, 24, 8, 0.2, 1.5, 0.2, 40, 24, 0.32, 1.2, 1.5, 1, 0.3, 12, 1, 1, 1, 1, 2, 1, 0.2, 1, -45, 1, 1, 1, 0, 0, 1, 0, 0.5, 18, 0, 0, 0, ...extrasOff]),
  new Uint8Array(big * big * 4).fill(200), new Uint8Array(big * big).fill(255), big, big);
assert.strictEqual(r.glass.length, big * big * 4);
console.log(`ok (${eng.kind}); 1000x1000 render ${Date.now() - t} ms`);
