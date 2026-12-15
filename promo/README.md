# Liquid Glass for Adobe launch film

The entry point is `index.html`. The six beat compositions live in `compositions/`. Edit copy there, styling in `style.css`, pacing in the root clip timings, and motion in `motion.js`. The source responds to the HyperFrames `hf-seek` event. The square cut uses the same timeline with the layout in `style.css` and the `?square=1` entry point.

The two demo plates are included. `plates.html` calls the website stage, with promo-specific backdrop, mask and parameter inputs added to the copy of `stage.js`. The worker, engine bridge, looks and WASM are copied from `docs/`. The plate recorder advances the browser stage at 30 fps. The interface around the first plate is a simplified product demo. The capture runs in Chromium without any Adobe host application.

The sound bed and click cues come from `score.mjs`. The WebP is silent and loops at 15 fps for the README.

## Render locally

With Node.js, Playwright Core, Chromium and FFmpeg available, run these commands from `promo/`.

```powershell
node score.mjs
node render.mjs plates
node render.mjs wide
node render.mjs square
powershell -NoProfile -ExecutionPolicy Bypass -File export.ps1
```

Set `PLAYWRIGHT_MODULE`, `PROMO_CHROME`, and `PROMO_FFMPEG` when those tools are outside the module search path or PATH. Pass the FFmpeg path through `-FFmpeg` to `export.ps1` if needed. The existing plate videos and score let you skip the first two commands for typography or timing edits.

Open the source directory in the HyperFrames desktop app for timeline editing. The delivery build used the bundled local Chromium renderer because the HyperFrames CLI was unavailable on the production machine. Geist Mono substitutes for Doto in the pain beat.
