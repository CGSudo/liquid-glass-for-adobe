# Liquid Glass showcase: eleven looks, step by step

Liquid Glass for Adobe by CGSudo. The saved project was tested in After Effects 2027 on Windows. The motion updates below are in the JSX generator.

**Get it:** run [`LiquidGlass-Showcase.jsx`](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Showcase.jsx) with **File › Scripts › Run Script File…**. It builds every comp below into a folder named *Liquid Glass showcase*. Or open [`LiquidGlass-Showcase.aep`](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Showcase.aep) (After Effects 2027 or later).

[Exact settings for the saved project](showcase-settings.md). Run the JSX to build the scenes and motion controls described here.

## How every comp is built
1. **Background:** most scenes use a solid with **Generate › 4-Color Gradient**. Some use shelves, foliage or an animated **Backdrop layer**. Colour and detail behind the glass make refraction visible.
2. **Glass shapes:** shape or text layers set to **0% Opacity**. They stay selectable and movable.
3. **Glass layer:** one full-frame **adjustment layer** named *Liquid Glass*, carrying the **Liquid Glass** effect. Pick the shapes in **Shape from layer** and **Layer 2…8**.
   - Shapes in the same glass layer **merge**: they fuse when closer than **Merge** px.
   - For glass that **overlaps** without merging, use one glass layer per shape.
4. **Settings:** start from a look, then change the few values listed for each comp.
5. **Motion:** open **Controls › Effects** in each comp to adjust its sliders. The defaults animate when you preview the timeline. **Player progress**, **Build progress**, and **Reveal progress** have keyframes you can retime or scrub.

| Look | Shine | Lens | Dispersion | Frost | Vividness | Emboss | Edge glare | Glare focus | Glare size | Fresnel | Other |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Apple Clear | 1 | 60 | 25 | 0 | 1.15 | 0 | 0.9 | 0.35 | 30 | 0.4 | |
| Apple Frost | 1 | 50 | 20 | 18 | 1.2 | 0 | 0.8 | 0.3 | 24 | 0.35 | Sharp rim 0.85, Brightness 0.08 |
| Apple Dome | 0.6 | 120 | 40 | 0 | 1.1 | 0 | 1 | 0.6 | 20 | 0.6 | Dome 0.35, Sheen 0.3 |

## The comps
1. **Green Discs** (1080×1350): two big clear discs overlapping on deep green.
   - Each disc has its **own** glass layer, so both rims stay visible where they cross.
   - A blurred green stroke behind them gives the lens something to bend.
   - Settings: Apple Clear, Lens 70, Edge width 46.
   - **Disc drift (%)** scales the opposing disc moves.
2. **Glass Widget** (1080×1350): a clear weather card over foliage.
   - Foliage: **Fractal Noise** (Contrast 160, Scale 260), **Tritone** greens, Gaussian Blur 6.
   - Glass: Apple Clear, Lens 45, Edge width 30, Frost 2, Fresnel 0.5.
   - Type: Inter Tight Light / ExtraLight sits *above* the glass layer.
   - **Weather drift (deg/s)** sets the speed of the foliage evolution.
3. **Music Player** (1920×1080): a frosted card over glossy blue and peach waves.
   - Waves: thick blurred strokes. Keep stroke layers at **Position 0,0**, because their path points are comp pixels.
   - Glass: Apple Frost, Frost 26, Edge width 34.
   - **Player progress (%)** drives the white playhead along the progress bar while the waves drift.
4. **Liquid Merge** (1920×1080): three drops meet, fuse and split.
   - Settings: Apple Clear, **Merge 90**, Edge width 34, **Liquid** on (Viscosity 50, Stretch 25, Ripples 15).
   - **Merge cycle speed (%)** retimes the drop motion.
5. **Bubble Pair** (1920×1080) shows a small blue bubble approaching, fusing with, and peeling away from a larger clear bubble.
   - **Orbit speed (%)**, **Closest approach (px)**, and **Merge reach (px)** set the timing, closest horizontal distance, and bridge reach. At the default approach the outlines overlap by about 48 px, so **Merge 24** and **Liquid** off still allow the core to fuse the bubbles.
   - **Override: Layer 2** keeps the small bubble rounder and light blue with Bulge 1, Lens 150, Frost 0, and Tint amount 0.3. The override still adds a render pass. Turning Liquid off removes its temporal shape sampling and the smaller merge reach reduces render padding. Expect less work per frame. Speedup and visual parity need an After Effects render.
6. **Glass Bubble** (1080×1350): a full dome lens with a thin rainbow film.
   - Settings: Apple Dome, Dome 0.8, Lens 60, Edge width 60, **Iridescence 0.32**, Iridescence size 30, Fresnel 0.3. **Bubble bob (%)** scales the motion.
7. **Glass Mark** (1080×1080) holds a glass letter steady while amber and blue bands cross inside it. The hidden **Backdrop layer** keeps the exterior dark.
   - **Sweep speed (%)** and **Sweep travel (px)** move the bands. **Brightness** and **Lens strength** tune the glass.
8. **Fluted Glass** (1080×1350) shows a coral vase sliding from an open cream shelf behind a framed reeded cabinet door. The same silhouette breaks into vertical slices through the glass.
   - **Vase travel (px)** and **Speed (%)** set the slide. **Flute width (px)** defaults to 54 and **Flute strength** to 1.
9. **Glass Slabs 3D** (1080×1350) assembles a three-step staircase on opaque stringers, then orbits the camera to show depth and tread edges.
   - The shapes are **3D layers** under a camera. Each tread gets its own frosted glass layer.
   - **Build progress (%)** and **Tread stagger (%)** set the assembly. **Camera orbit (deg)** changes the final angle, and **Thickness (px)** adjusts all three treads.
10. **Glass Ribbons** (1080×1350): thick glossy ribbons.
    - Stroked paths make glass too.
    - Settings: Apple Clear, Merge 40, Edge width 60, Dome 0.8, Lens 110, a green tint at 0.25.
    - **Ribbon sway (%)** scales the opposing ribbon moves.
11. **Launch Mark** (1080×1080) opens a frosted disc from the centre, settles a thick glass letter into it, then sweeps prismatic stripes through the letter.
    - **Reveal progress (%)** drives the iris and letter reveal. **Settle amount (px)** sets the letter's travel. **Stripe speed (%)** and **Dispersion** tune the sweep.
    - **Support Precomps › Launch Mark — Stripe Backdrop** contains the oversized Venetian Blinds source. The hidden precomp feeds the letter's **Backdrop layer**. Its own **Stripe travel (px)** slider sets the sweep distance.

The marks use an original letter, not a brand logo. Swap in your own artwork.
