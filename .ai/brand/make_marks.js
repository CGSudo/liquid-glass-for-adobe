// Builds three logo concepts as pure SVG paths (256 viewBox, black first) and a glass treatment board.
const fs = require("fs");
const f = (n) => +n.toFixed(1);
// Metaball bridge between two circles (Varun Vachhar's construction): smooth neck = the "Merge" idea.
function metaball(c1, r1, c2, r2, v = 0.5, handle = 2.4) {
  const d = Math.hypot(c2[0] - c1[0], c2[1] - c1[1]);
    // Overlapping circles start the neck from their intersection; apart, from the tangents.
  const ov = d < r1 + r2, u1 = ov ? Math.acos((r1 * r1 + d * d - r2 * r2) / (2 * r1 * d)) : 0, u2 = ov ? Math.acos((r2 * r2 + d * d - r1 * r1) / (2 * r2 * d)) : 0;
  const ang = Math.atan2(c2[1] - c1[1], c2[0] - c1[0]), maxS = Math.acos((r1 - r2) / d);
  const p = (c, a, r) => [c[0] + r * Math.cos(a), c[1] + r * Math.sin(a)];
  const a1 = ang + u1 + (maxS - u1) * v, a2 = ang - u1 - (maxS - u1) * v;
  const a3 = ang + Math.PI - u2 - (Math.PI - u2 - maxS) * v, a4 = ang - Math.PI + u2 + (Math.PI - u2 - maxS) * v;
  const P1 = p(c1, a1, r1), P2 = p(c1, a2, r1), P3 = p(c2, a3, r2), P4 = p(c2, a4, r2);
  const tot = r1 + r2, d2 = Math.min(v * handle, Math.hypot(P1[0] - P3[0], P1[1] - P3[1]) / tot) * Math.min(1, (d * 2) / tot);
  const h1 = r1 * d2, h2 = r2 * d2, hp = Math.PI / 2;
  const H1 = p(P1, a1 - hp, h1), H2 = p(P2, a2 + hp, h1), H3 = p(P3, a3 + hp, h2), H4 = p(P4, a4 - hp, h2);
  const P = (q) => `${f(q[0])} ${f(q[1])}`;
  // Two circles plus the neck, all wound clockwise so nonzero fill unions them (no arc-flag guessing).
  const circle = (c, r) => `M${f(c[0] - r)} ${f(c[1])}a${r} ${r} 0 1 1 ${2 * r} 0a${r} ${r} 0 1 1 ${-2 * r} 0Z`;
  const area = (q) => q.reduce((t, a, i) => { const b = q[(i + 1) % q.length]; return t + a[0] * b[1] - b[0] * a[1]; }, 0);
  const neck = area([P1, P3, P4, P2]) > 0 ? `M${P(P1)}C${P(H1)} ${P(H3)} ${P(P3)}L${P(P4)}C${P(H4)} ${P(H2)} ${P(P2)}Z`
    : `M${P(P2)}C${P(H2)} ${P(H4)} ${P(P4)}L${P(P3)}C${P(H3)} ${P(H1)} ${P(P1)}Z`;
  // One continuous outline (big arc, neck, small arc, neck) so the glass rim has no inner seams.
  const sw = area([P1, P3, P4, P2]) > 0 ? 1 : 0;
  return `M${P(P1)}C${P(H1)} ${P(H3)} ${P(P3)}A${r2} ${r2} 0 1 ${sw} ${P(P4)}C${P(H4)} ${P(H2)} ${P(P2)}A${r1} ${r1} 0 1 ${sw} ${P(P1)}Z`;
}
// A · Merge: a large drop absorbing a small one, the product's signature liquid merge.
const A = metaball([110, 148], 76, [198, 62], 32, 0.6);
// B · Lens: a glass disc that bends the line passing through it (refraction).
const B = `M128 28a100 100 0 1 1 0 200a100 100 0 1 1 0-200Z M28 116h64c22 0 26 24 48 24h88v-22h-88c-22 0-26-24-48-24H28Z`;
// C · Rim: a soft squircle with Apple-style edge light, the glass pane.
const sq = (x, y, s, r) => `M${x + r} ${y}h${s - 2 * r}c${r * .552} 0 ${r} ${r * .448} ${r} ${r}v${s - 2 * r}c0 ${r * .552}-${r * .448} ${r}-${r} ${r}h-${s - 2 * r}c-${r * .552} 0-${r}-${r * .448}-${r}-${r}v-${s - 2 * r}c0-${r * .552} ${r * .448}-${r} ${r}-${r}Z`;
const C = sq(28, 28, 200, 64) + " " + sq(48, 52, 172, 52);
const marks = { A: ["Merge", "Two drops of glass fusing into one: the effect people remember Liquid Glass for.", A],
  B: ["Lens", "A glass disc bending the line that runs through it: refraction, in one stroke.", B],
  C: ["Pane", "A soft glass pane caught by light along one edge: the material itself.", C] };
for (const [k, [, , d]] of Object.entries(marks))
  fs.writeFileSync(`mark-${k}.svg`, `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256"><path fill="#101216" fill-rule="${k === "A" ? "nonzero" : "evenodd"}" d="${d}"/></svg>\n`);
// Glass treatment: the mark becomes frosted glass over a slow blue-violet light.
fs.writeFileSync("logo-mark.svg", `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256"><defs>
<linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#ffffff" stop-opacity=".92"/><stop offset=".55" stop-color="#cfe0ff" stop-opacity=".55"/><stop offset="1" stop-color="#8b7bff" stop-opacity=".45"/></linearGradient>
<linearGradient id="e" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff"/><stop offset=".5" stop-color="#fff" stop-opacity=".1"/><stop offset="1" stop-color="#6ca8ff" stop-opacity=".8"/></linearGradient></defs>
<path fill="url(#g)" d="${A}"/><path fill="none" stroke="url(#e)" stroke-width="3" d="${A}"/></svg>\n`);
const card = (k, [name, why, d]) => `<section class="c"><h3>${k} · ${name}</h3><p>${why}</p>
<div class="row">${[160, 64, 32, 16].map((s) => `<div class="sz"><svg width="${s}" height="${s}" viewBox="0 0 256 256"><path fill="#101216" fill-rule="${k === "A" ? "nonzero" : "evenodd"}" d="${d}"/></svg><i>${s}px</i></div>`).join("")}
<div class="sz inv"><svg width="64" height="64" viewBox="0 0 256 256"><path fill="#fff" fill-rule="${k === "A" ? "nonzero" : "evenodd"}" d="${d}"/></svg><i>reversed</i></div></div>
<div class="glass"><div class="orb o1"></div><div class="orb o2"></div><div class="orb o3"></div>
<div class="mk" style="--m:url('data:image/svg+xml,${encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256"><path fill-rule="${k === "A" ? "nonzero" : "evenodd"}" d="${d}"/></svg>`)}')"></div>
<svg class="rim" viewBox="0 0 256 256"><defs><linearGradient id="r${k}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff"/><stop offset=".45" stop-color="#fff" stop-opacity=".08"/><stop offset="1" stop-color="#9cc2ff" stop-opacity=".9"/></linearGradient></defs><path fill="none" stroke="url(#r${k})" stroke-width="2.5" fill-rule="${k === "A" ? "nonzero" : "evenodd"}" d="${d}"/></svg>
<b>Liquid Glass</b></div></section>`;
fs.writeFileSync("logo-concepts.html", `<!doctype html><meta charset="utf-8"><title>Liquid Glass · logo concepts</title>
<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Geist:wght@400;600&family=Doto:wght@700&display=swap" rel="stylesheet">
<style>body{margin:0;background:#f7f8fa;color:#101216;font:15px/1.5 Geist,system-ui;padding:48px}h1{font-weight:600;letter-spacing:-.03em;margin:0 0 4px}
.k{font:700 11px Doto,monospace;letter-spacing:.14em;text-transform:uppercase;color:#5f6673}.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:24px;margin-top:28px}
.c{background:#fff;border-radius:24px;padding:24px;box-shadow:0 1px 0 rgba(16,18,22,.06),0 20px 50px rgba(16,18,22,.06)}h3{margin:0;font-weight:600}.c p{color:#5f6673;margin:6px 0 18px;min-height:44px}
.row{display:flex;align-items:flex-end;gap:16px}.sz{display:grid;justify-items:center;gap:6px}.sz i{font:700 10px Doto,monospace;color:#8a909b;font-style:normal}.inv{background:#101216;border-radius:14px;padding:10px}
.glass{position:relative;height:280px;margin-top:22px;border-radius:20px;overflow:hidden;background:#101216;display:grid;place-items:center}
.orb{position:absolute;border-radius:50%;filter:blur(30px);opacity:.9;animation:f 14s var(--e,ease-in-out) infinite alternate}.o1{width:190px;height:190px;background:#0057ff;left:-20px;top:30px}.o2{width:150px;height:150px;background:#8b7bff;right:0;top:-10px;animation-delay:-5s}.o3{width:120px;height:120px;background:#6ce1ff;left:45%;bottom:-30px;animation-delay:-9s}
@keyframes f{to{transform:translate(40px,-25px) scale(1.15)}}
.mk{-webkit-mask:var(--m) center/100% 100% no-repeat;mask:var(--m) center/100% 100% no-repeat;position:absolute;width:256px;height:256px;left:calc(50% - 128px);top:2px;backdrop-filter:blur(18px) saturate(1.6) brightness(1.25);-webkit-backdrop-filter:blur(18px) saturate(1.6) brightness(1.25);background:linear-gradient(135deg,rgba(255,255,255,.38),rgba(255,255,255,.06))}
.rim{position:absolute;width:256px;height:256px;left:calc(50% - 128px);top:2px}.glass b{position:absolute;bottom:14px;font-weight:600;letter-spacing:-.02em;color:#eef2f8}
.rec{margin-top:28px;background:#101216;color:#eef2f8;border-radius:20px;padding:22px 26px}.rec b{color:#9cc2ff}
@media (prefers-reduced-motion:reduce){.orb{animation:none}}</style>
<div class="k">CGSudo · Liquid Glass for Adobe</div><h1>Logo concepts</h1>
<p style="color:#5f6673;max-width:720px">Three directions, each one idea in one sentence. Top row: black master at true 160, 64, 32 and 16 px, plus reversed. Bottom: the same mark as frosted glass over moving light.</p>
<div class="grid">${Object.entries(marks).map(([k, v]) => card(k, v)).join("")}</div>
<div class="rec"><b>My pick: A · Merge.</b> It's the only one that shows what's unique to this product (shapes melting together like liquid), it still reads as a dot-and-drop at 16 px, and it can move: the small drop can slide in and fuse in the app splash, the installer and the site. B is the strongest pure "glass" symbol; C is the safest but closest to generic app icons.</div>
`);
console.log("ok");
