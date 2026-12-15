// Shared DOM controls for the Photoshop UXP panel and Illustrator WebView2 panel.
(function () {
  const infoIcon = '<svg class="i" aria-hidden="true" viewBox="0 0 16 16" width="14" height="14">' +
    '<circle cx="8" cy="8" r="6.2" fill="none" stroke="currentColor" stroke-width="1.3"/>' +
    '<path d="M8 7.2v4M8 4.9v.1" fill="none" stroke="currentColor" stroke-width="1.3" stroke-linecap="round"/>' +
    '</svg>';

  function disclosure(label, icon, body, initiallyOpen = false) {
    const button = document.createElement("button");
    button.className = "disclosure";
    button.type = "button";
    button.innerHTML = '<span class="chevron" aria-hidden="true"></span>' + icon;
    const title = document.createElement("span");
    title.textContent = label;
    button.appendChild(title);
    const setOpen = (open) => {
      button.setAttribute("aria-expanded", String(open));
      body.style.display = open ? "block" : "none";
    };
    setOpen(initiallyOpen);
    button.addEventListener("click", () => setOpen(body.style.display === "none"));
    return button;
  }

  function info(label, id, entry, bindHelp) {
    // The WebView panel supplies local labels alongside the shared glossary.
    entry = window.LiquidGlassHelp?.[id] || entry;
    if (!entry) throw new Error("Missing help setting: " + id);
    const button = document.createElement("button");
    button.type = "button";
    button.className = "row-info";
    button.innerHTML = infoIcon;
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

  const api = { disclosure, info, infoIcon, suggestedLook };
  if (typeof module !== "undefined" && module.exports) module.exports = api;
  else window.LiquidGlassPanel = api;
})();
