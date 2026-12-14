# After Effects: performance, liquid motion and the keynote look: findings (2026-12-14)

Insight only, nothing built. Sources:
- measurements on AE 2027 (aerender, 1080p, MFR off);
- reading the code;
- a read-only council: Codex gpt-6.2-astra, and Antigravity gemini-4-hydrogen-medium. Antigravity's first run was blocked by headless permissions, so it was re-run with file tools only.

## Measurements (peak working set of the render process)
| Project | Peak | Note |
|---|---|---|
| no glass | 1,842 MB | AE baseline |
| one glass (800×400, adjustment layer) | 2,786 MB | +0.94 GB |
| one full-frame frosted glass + shadow | 2,768 MB | |
| keynote template: 3 stacked direct-on-layer glasses | **13,441 MB** | 334 CPU-s for 180 frames, ~0.58 s/frame wall |

Timing, first cold run: one small glass adds about 60 ms per frame, and full-frame frosted glass about 350 ms per frame. Repeat runs read AE's disk cache and look free.

## Why it is heavy (verified in code)
1. **Every direct-on-layer glass re-renders everything below it, twice per frame.**
   - Where: `UnderFrame` is built in both `SmartPreRender` and `SmartRender` (`LiquidGlassAE.cpp:659`, `:758`). Each build calls `AEGP_RenderAndCheckoutLayerFrame` on the helper layer, at full comp size, 8-bit.
   - Stacked glass compounds: the top glass pulls every glass below it, and each of those pulls its own backdrop. AE caches those frames.
   - Both council members flag this as the main suspect. Which share of the 13 GB it accounts for is not yet measured: the scenes differ.
   - There is **no region-of-interest option** for AEGP layer renders. `AEGP_LayerRenderOptionsSuite2` only has time, time step, world type and downsample. So "just render a smaller area" is not available. Antigravity's `AEGP_SetROI` does not exist in the SDK.
2. **Engine memory.** `core/src/lib.rs` `render()` holds about 40–50 bytes/pixel of f32 planes (distance, height, 3 RGB, coverage, shadow, halo, blur temps). It clones coverage for shadow and halo even when they are off (lib.rs:178).
3. **Threads inside threads.** The engine starts `available_parallelism()` threads (lib.rs:164, 512) inside AE's own render threads, and each thread keeps scratch of up to 48 MB (`TrimScratch`, LiquidGlassAE.cpp:631).

## Performance options (ranked by gain/effort, council + own read)
| # | Change | Gain | Effort | Note |
|---|---|---|---|---|
| A | Default to the adjustment-layer path: a "Make Glass" action turns the selected art into a hidden matte plus an adjustment layer at its place | removes the extra backdrop renders completely (AE hands the composite to an adjustment effect for free) | medium | Codex's pick. Keeps one-click UX via the action, not via a hidden helper. Existing direct-on-layer projects keep working. |
| B | Request the helper render once per frame, not twice | up to 2× fewer backdrop renders | low | keep A's fallback for old projects |
| C | One engine thread per frame under AE (AE already renders frames in parallel) | less thread churn and scratch memory | trivial | keep threads for the single-frame preview if benchmarks say so |
| D | Frost at reduced resolution (0.5× or 0.25×, like Apple's backdrop sampling); masks, normals and rims stay full resolution | 4–16× less backdrop memory and blur time | medium | keep full resolution for clear glass over fine text |
| E | Skip shadow and halo buffers when off; share one blur temp | small–medium | low | |
| F | GPU (DirectX/Metal) | large | very high | defer; it doesn't remove the backdrop dependency |

## Faked liquid motion (both council members agree on the method)
- **Stateless:** each frame samples the layer's full transform (parenting included) at 6–8 earlier comp times over about 0.5–1 s. It treats the motion as acceleration and runs it through a damped-spring response analytically, so no frame depends on another (multi-frame rendering safe, frames can render in any order).
- **Shape warp before the glass is computed:**
  - stretch along the motion and thin across it (area kept);
  - a lagging tail;
  - edge ripples that decay after a sudden change;
  - optional droplets that pinch off (metaball threshold / existing smooth union).
- **Inside the glass, optional:** slow flowing refraction noise, so it reads as liquid even at rest.
- **Controls** (keyframeable; ranges to tune by eye):

| Control | Default | Maps to |
|---|---|---|
| Liquid motion (on/off) | off | |
| Amount | 100% | overall displacement |
| Viscosity | 45% | damping ratio ~0.25–1.0 (thick = settles slowly, no bounce) |
| Surface tension | 50% | spring speed ~1–4 Hz, and how strongly droplets pull back together |
| Stretch | 15–40% | elongation with speed |
| Tail / slosh | 30–50% | how far the trailing edge lags |
| Ripples | 0–25% | edge waves after sudden moves |
| Droplets | 0% | split threshold |
| Max displacement | 32 px | cap; also grows the render area |

- **Risks:**
  - very fast moves and cuts (clamp, then reset);
  - rotation and parenting (sample the world transform);
  - motion blur (sample per shutter time);
  - thin letters folding;
  - cache dependencies: the sampled motion must be mixed into the frame's cache key.
- **Cheaper fallback:** velocity-only squash and stretch (2 samples): no settle or wobble.

## Keynote look (own critique)
- **Typography.** Arial Bold reads generic. Inter Tight (installed, open licence, closest open SF Pro substitute) in SemiBold for display, with tight tracking (−3 to −4%), and Inter for body. Hierarchy comes from weight and size together, not size alone.
- **Background.** Screened radial ramps read as stock "glow", not Apple. Apple's Liquid Glass imagery is a rich, smooth, flowing colour field (wallpaper-like ribbons/swirls) with real detail for the glass to bend. In AE, built-in effects can make it: Fractal Noise → Turbulent Displace → a colour map, slowly evolving.
- **Glass needs detail behind it.** It only shows on a varied backdrop. On smooth gradients it looks like embossed plastic.

## Outcome (built and measured the same day)
| Keynote scene, AE 2027, 1080p, 180 frames | Peak | CPU-s | Wall |
|---|---|---|---|
| scene without glass | 9,074 MB | 53 | 29 s |
| 3 glass, direct-on-layer (0.8.0 route) | 13,555 MB | 554 | 167 s |
| same 3 glass, adjustment route | 9,114 MB | 93 | 45 s |
| new keynote template (5 glass + Liquid motion, no turbulence) | 4,844 MB | 102 | 50 s |

- **Route.** Dropping Liquid Glass on a layer now converts it, in the idle hook, to the adjustment route (`aftereffects/Source/GlassConvert.h`).
- **Hidden source checks.** "Shape from layer" ignores the source's opacity and effects, so a source at 0% stays a valid outline (all 4 hiding variants tested).
- **Self-reference.** An adjustment layer reading its own outline does not work.
- **Liquid motion.** It works, and is identical with MFR on and off.
- **Not yet run:** the idle-hook trigger itself. `AEGP_ExecuteScript` from idle needs a visible AE session: hidden `-noui` instances exit before idle. The conversion script was run directly in AE and verified.
