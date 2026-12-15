// Shared DOM controls for the Photoshop UXP panel and Illustrator WebView2 panel.
(function () {
  function disclosure(label, icon, body) {
    const button = document.createElement("button");
    button.className = "disclosure";
    button.type = "button";
    button.innerHTML = '<span class="chevron">▸</span>' + icon;
    const title = document.createElement("span");
    title.textContent = label;
    button.appendChild(title);
    const setOpen = (open) => {
      button.setAttribute("aria-expanded", String(open));
      button.firstChild.textContent = open ? "▾" : "▸";
      body.style.display = open ? "block" : "none";
    };
    setOpen(false);
    button.addEventListener("click", () => setOpen(body.style.display === "none"));
    return button;
  }

  function info(label, id, entry, bindHelp) {
    if (!entry) throw new Error("Missing help setting: " + id);
    const button = document.createElement("button");
    button.type = "button";
    button.className = "row-info";
    button.textContent = "ⓘ";
    button.setAttribute("aria-label", "Help for " + label);
    button.setAttribute("data-setting", id);
    button.setAttribute("title", [entry.text, entry.tip].filter(Boolean).join(" "));
    bindHelp(button, entry.text);
    return button;
  }

  function suggestedLook(rgb) {
    if (!rgb) return "Liquid Glass";
    const [r, g, b] = rgb;
    const luminance = (0.2126 * r + 0.7152 * g + 0.0722 * b) / 255;
    if (luminance > 0.72) return "Smoked";
    if (Math.max(r, g, b) - Math.min(r, g, b) > 48) return "Frosted";
    return luminance < 0.28 ? "Apple Clear" : "Liquid Glass";
  }

  const api = { disclosure, info, suggestedLook };
  if (typeof module !== "undefined" && module.exports) module.exports = api;
  else window.LiquidGlassPanel = api;
})();
