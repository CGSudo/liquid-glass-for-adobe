const fs = require("node:fs");
const path = require("node:path");
const root = path.join(__dirname, "../..");
const shared = require(path.join(root, "photoshop/help.js"));
const source = path.join(root, ".ai/brand/ui/help.md");
const plain = (text) => text.replace(/\*\*([^*]+)\*\*|`([^`]+)`/g, (_, bold, code) => bold || code);
const entries = {};

// Keep the shared keys and fall back to the generated glossary in source packages.
if (fs.existsSync(source)) {
  for (const line of fs.readFileSync(source, "utf8").split(/\r?\n/)) {
    if (!line.startsWith("| **")) continue;
    const [, name, group, text, tip] = line.split("|").map((field) => field.trim());
    const label = /^\*\*(.+?)\*\*/.exec(name)?.[1];
    const id = label?.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "");
    if (!id || !group || !text || Object.hasOwn(entries, id)) {
      throw new Error("Missing or duplicate help setting ID: " + name);
    }
    entries[id] = { label, text: plain(text), tip: plain(tip || "") };
  }
  if (!Object.keys(entries).length) throw new Error("No help settings found in " + source);
}

const help = { ...shared, ...entries };
const sourceSettings = {
  "source-bulge": "full-shape-lens",
  "source-lens": "lens-bend",
  "source-frost": "frost",
  "source-tint-colour": "tint-colour",
  "source-tint-amount": "tint-amount",
};
for (const [id, base] of Object.entries(sourceSettings)) {
  if (!entries[id]) help[id] = {
    ...help[base], label: help[id].label, text: help[base].text + " Applies to the selected shape.",
  };
}
help["liquid-merge"] = entries["liquid-merge"] || {
  label: "Liquid merge",
  text: "Fuses nearby shapes into one glass body using Merge distance.",
  tip: "Turn it on for liquid bridges. Turn it off to keep gaps and retain the saved distance.",
};
help["source-override"] = entries["source-override"] || {
  label: "Shape override",
  text: "Gives the selected shape its own bulge, lens, frost, and tint.",
  tip: "Enable it to vary one shape in a group. Click OK to apply.",
};
for (const [id, { label, text, tip }] of Object.entries(help)) {
  help[id] = { label, text: text.replace(/\bpx\b/g, "pt"), tip: (tip || "").replace(/\bpx\b/g, "pt") };
}

fs.writeFileSync(process.argv[2], "window.LiquidGlassHelp = " + JSON.stringify(help).replace(/</g, "\\u003c") + ";\n");
