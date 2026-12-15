const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { JSDOM } = require("jsdom");
const key = "sudoLiquidGlass.setupTheme";
const html = fs.readFileSync(path.join(__dirname, "setup.html"), "utf8");
const looks = fs.readFileSync(path.join(__dirname, "../photoshop/looks.js"), "utf8");

function openSetup(dark, savedTheme) {
  const { window } = new JSDOM(html, { url: "https://setup.liquidglass/setup.html", runScripts: "outside-only" });
  const { document, localStorage } = window;
  const sent = [];
  const system = new window.EventTarget();
  system.matches = dark;
  window.matchMedia = (query) => query === "(prefers-color-scheme: dark)" ? system : { matches: true };
  window.chrome = { webview: { postMessage: (message) => sent.push(message), addEventListener() {} } };
  window.requestAnimationFrame = () => 0;
  window.HTMLCanvasElement.prototype.getContext = () => ({ drawImage() {} });
  window.createStage = () => ({ setLook() {}, start() {} });
  if (savedTheme !== undefined) localStorage.setItem(key, savedTheme);
  window.eval(looks);
  window.eval([...document.scripts].find((script) => !script.src).textContent);
  const toggle = document.getElementById("themeSwitch");
  return {
    window, localStorage, toggle,
    preferDark(matches) {
      system.matches = matches;
      system.dispatchEvent(new window.Event("change"));
    },
    expectTheme(theme) {
      assert.equal(document.documentElement.dataset.theme, theme);
      assert.equal(toggle.getAttribute("aria-checked"), String(theme === "dark"));
      assert.equal(sent.filter((message) => message.startsWith("theme:")).at(-1), "theme:" + theme);
    }
  };
}

const light = openSetup(false);
const dark = openSetup(true);
light.expectTheme("light");
dark.expectTheme("dark");
assert.equal(light.localStorage.getItem(key), null);
light.preferDark(true);
light.expectTheme("dark");
light.toggle.click();
light.expectTheme("light");
assert.equal(light.localStorage.getItem(key), "light");
light.preferDark(false);
light.preferDark(true);
light.expectTheme("light");

const savedLight = openSetup(true, light.localStorage.getItem(key));
savedLight.expectTheme("light");
savedLight.toggle.click();
savedLight.expectTheme("dark");
assert.equal(savedLight.localStorage.getItem(key), "dark");
const savedDark = openSetup(false, savedLight.localStorage.getItem(key));
savedDark.expectTheme("dark");

for (const setup of [light, dark, savedLight, savedDark]) setup.window.close();
console.log("setup theme: Windows defaults, switch, native message and persistence passed");
