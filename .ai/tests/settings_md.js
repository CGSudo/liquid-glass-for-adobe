// Turns the raw dumps (dump_settings.ps1) into exact-settings Markdown: per comp, every layer top to bottom, its transform,
// contents and effects; for Liquid Glass only the values that differ from the plug-in's defaults (read from GlassHost.h),
// plus which layers fill its slots and any per-layer Overrides.
// usage: node settings_md.js <dump.txt> <out.md> <title>
const fs = require("fs"), path = require("path");
const [dumpFile, outFile, title] = process.argv.slice(2);
const host = fs.readFileSync(path.join(__dirname, "../../aftereffects/Source/GlassHost.h"), "utf8");

// Param id -> { label, kind, default } from enum ParamId + kRows + kDefaults.
const body = host.split("enum ParamId {")[1].split("};")[0].replace(/\/\/.*$/gm, "");
const ids = {}; let v = 0;
for (const n of body.split(",").map((s) => s.trim()).filter(Boolean)) { const m = n.match(/(\w+)\s*=\s*(\d+)/); if (m) { v = +m[2]; ids[m[1]] = v; } else ids[n] = ++v; }
const kDefaults = host.match(/kDefaults\[kCoreCount\] = \{([^}]+)\}/)[1].split(",").map((s) => parseFloat(s));
const rows = {};
for (const m of host.matchAll(/\{ (P_\w+), (K_\w+), (-?\d+), (?:"([^"]*)"|nullptr), (-?[\d.]+)f?, (-?[\d.]+)f?, (-?[\d.]+)f?,/g)) {
  const [, id, kind, core, label, , , dflt] = m;
  let d = parseFloat(dflt);
  if (kind === "K_COLOR") d = +core >= 0 ? [kDefaults[+core], kDefaults[+core + 1], kDefaults[+core + 2]] : [1, 1, 1];
  if (kind === "K_POPUP" || kind === "K_LOOK") d = kind === "K_LOOK" ? 1 : (+core >= 0 ? kDefaults[+core] + 1 : d || 1);
  rows[ids[id]] = { id, kind, label, dflt: d };
}

// Parse facts.
const comps = new Map();
// The dump arrives in chunks out of order: read every comp header first, then the facts.
const allLines = fs.readFileSync(dumpFile, "utf8").split("\n").map((l) => l.trim());
allLines.sort((x, y) => (y.startsWith("C|") ? 1 : 0) - (x.startsWith("C|") ? 1 : 0));
for (const line of allLines) {
  const f = line.split("|");
  if (f[0] === "C" && f.length >= 6) comps.set(f[1], { w: f[2], h: f[3], dur: f[4], fps: f[5], layers: new Map() });
  else if (f[0] === "L" && f.length >= 6) { const c = comps.get(f[1]); if (c) layer(c, +f[2]).head = { name: f[3], type: f[4], flags: f[5] }; }
  else if (f[0] === "E" && f.length >= 5) { const c = comps.get(f[1]); if (c) layer(c, +f[2]).effects.push({ name: f[3], match: f[4], props: [] }); }
  else if (f[0] === "P" && f.length >= 7) {
    const c = comps.get(f[1]); if (!c) continue;
    const L = layer(c, +f[2]), group = f[3], name = f[4], match = f[5], value = f.slice(6).join("|");
    if (group.startsWith("fx:")) { const e = L.effects[L.effects.length - 1]; if (e) e.props.push({ group, name, match, value }); }
    else L.props.push({ group, name, match, value });
  }
}
function layer(c, i) { if (!c.layers.has(i)) c.layers.set(i, { props: [], effects: [] }); return c.layers.get(i); }

const num = (s) => s.split(",").map(Number);
const same = (a, b) => Array.isArray(b) ? a.length >= 3 && b.every((x, i) => Math.abs(a[i] - x) < 1e-3) : Math.abs(a[0] - b) < 1e-3;
const hex = (rgb) => "#" + rgb.slice(0, 3).map((x) => Math.round(Math.min(1, Math.max(0, x)) * 255).toString(16).padStart(2, "0")).join("");
const fmt = (val) => {
  if (val.startsWith("anim ")) return "animated: " + val.slice(5).split("; ").map((k) => { const [t, x] = k.split(/:(.*)/); return `${t} → ${pretty(x)}`; }).join(", ");
  return pretty(val);
};
const pretty = (x) => {
  if (/^-?[\d.]+(,-?[\d.]+){3}$/.test(x)) { const a = num(x); if (a.every((n) => n >= 0 && n <= 1)) return `${hex(a)} (${a.slice(0, 3).join(", ")})`; }
  if (x.startsWith("font=")) return x.split(";").filter((s) => !s.startsWith("fill=")).join(", ").replace(/=/g, " ");
  return x.replace(/,/g, ", ");
};

let md = `# ${title}: exact settings\n\nGenerated from the saved project, so these are the values the comps really use (Liquid Glass for Adobe by CGSudo, tested in After Effects 2027 on Windows).\n\n`;
md += `How to read it:\n- **Layers** are listed top to bottom, as in the Timeline.\n- **Art layers** sit at **0% Opacity**. They only lend their outline to the glass, and you can still select and move them.\n- **Liquid Glass** lists only the controls changed from the effect's defaults, plus the layers in its slots. Anything not listed is at its default.\n- **Keyframes** are written as \`time → value\`.\n\n`;
const order = ["Green Discs", "Glass Widget", "Music Player", "Liquid Merge", "Bubble Pair", "Glass Bubble", "Glass Mark", "Fluted Glass", "Glass Slabs 3D", "Glass Ribbons", "Launch Mark"];
const rank = (n) => (order.indexOf(n) + 1) || 99;
for (const [name, c] of [...comps].sort((x, y) => rank(x[0]) - rank(y[0]))) {
  md += `## ${name}\n\n${c.w}×${c.h}, ${c.dur} s at ${c.fps} fps.\n\n`;
  const indices = [...c.layers.keys()].sort((a, b) => a - b);
  const nameOf = (i) => (c.layers.get(i) && c.layers.get(i).head ? c.layers.get(i).head.name : `layer ${i}`);
  for (const i of indices) {
    const L = c.layers.get(i); if (!L.head) continue;
    const hasText = L.props.some((p) => p.name === "Source Text"), hasShape = L.props.some((p) => p.group.startsWith("Contents"));
    const glass = L.effects.find((e) => e.match.startsWith("CGSudo Liquid Glass"));
    const type = hasText ? "Text" : hasShape ? "Shape" : /mode=undefined/.test(L.head.flags) ? "Camera" : glass ? "Adjustment layer (glass)" : L.head.type === "precomp" ? "Precomp" : L.head.type.startsWith("adjustment") ? "Adjustment layer" : "Solid";
    const modes = { 5216: "Multiply", 5220: "Screen" }; // AE BlendingMode values seen in these templates
    const flags = L.head.flags.replace(/mode=undefined/, "").replace(/size=\S+/, "").replace(/mode=(\d+)/, (m, n) => "blending mode " + (modes[n] || n)).trim();
    md += `### ${i}. ${L.head.name}: ${type}${flags ? ` (${flags})` : ""}\n\n`;
    const lines = [];
    for (const p of L.props) {
      if (p.group === "Transform") {
        const dflt = { "ADBE Opacity": "100", "ADBE Rotate Z": "0", "ADBE Rotate X": "0", "ADBE Rotate Y": "0", "ADBE Scale": /^100(,100)*$/ };
        const d = dflt[p.match]; if (d && (d instanceof RegExp ? d.test(p.value) : d === p.value)) continue;
        if (p.match === "ADBE Position" && type === "Adjustment layer (glass)") continue; // full-frame glass stays centred
        lines.push(`- ${p.name}: ${fmt(p.value)}`);
      } else if (p.name === "Source Text") lines.push(`- Text: ${fmt(p.value)}`);
      else if (p.group.startsWith("Contents") && !/Blend Mode|Composite|Miter|Line Join|Fill Rule|Dashes|Taper|Wave|Offset$|Skew|Anchor Point|Opacity$|Direction|Material Options/.test(p.group + p.name) && !(p.name === "Position" && p.value === "0,0")) {
        if (/Transform/.test(p.group) && /^(0|100|100,100|0,0)$/.test(p.value)) continue;
        lines.push(`- ${p.group.replace(/^Contents > /, "").replace(/Group 1 > Contents > /, "")} > ${p.name}: ${fmt(p.value)}`);
      } else if (p.group === "Masks") lines.push(`- Masks: ${p.value}`);
    }
    if (lines.length) md += lines.join("\n") + "\n\n";
    for (const e of L.effects) {
      if (e === glass) {
        const slots = [], changed = [], overrides = {};
        const usesLayers = e.props.some((p) => { const r = rows[+(p.match.match(/-(\d{4})$/) || [])[1]]; return r && r.kind === "K_LAYER" && +p.value > 0; });
        for (const p of e.props) {
          const id = +(p.match.match(/-(\d{4})$/) || [])[1]; const r = rows[id]; if (!r) continue;
          if (r.kind === "K_LAYER") { if (+p.value > 0) slots.push(`${r.label} = ${nameOf(+p.value)}`); continue; }
          if (/^P_OV(\d)_/.test(r.id)) { const k = r.id.match(/^P_OV(\d)_/)[1]; (overrides[k] = overrides[k] || []).push({ r, p }); continue; }
          if (r.kind === "K_POINT" && usesLayers) continue; // built-in shape centre: unused when layers give the outline
          const a = num(p.value); if (!(p.value.startsWith("anim") || !same(a, r.dflt))) continue;
          changed.push(`- ${r.label}: ${r.kind === "K_CHECK" && !p.value.startsWith("anim") ? (+p.value ? "on" : "off") : fmt(p.value)}`);
        }
        md += `**Liquid Glass**\n\n${slots.map((s) => "- " + s).join("\n")}\n${changed.length ? changed.join("\n") : "- (all other controls at defaults)"}\n\n`;
        for (const k of Object.keys(overrides)) {
          const on = overrides[k].find((o) => o.r.label === "Override"); if (!on || on.p.value === "0") continue;
          const slotName = k === "1" ? "Shape from layer" : `Layer ${k}`;
          md += `**Override: ${slotName}** (Override ticked)\n\n` + overrides[k].filter((o) => o.r.label !== "Override").map((o) => `- ${o.r.label}: ${fmt(o.p.value)}`).join("\n") + "\n\n";
        }
      } else {
        const ps = e.props.filter((p) => !/Compositing Options|GPU Rendering/.test(p.group + p.name));
        md += `**${e.name}**\n\n` + ps.map((p) => `- ${p.name}: ${fmt(p.value)}`).join("\n") + "\n\n";
      }
    }
  }
}
fs.writeFileSync(outFile, md);
console.log(`wrote ${outFile}: ${comps.size} comps, ${md.length} chars`);
