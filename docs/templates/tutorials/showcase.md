# Liquid Glass showcase: eleven looks, step by step

Liquid Glass for Adobe by CGSudo. Tested in After Effects 2027 on Windows.

**Get it:** run [`LiquidGlass-Showcase.jsx`](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Showcase.jsx) with **File › Scripts › Run Script File…**. It builds every comp below into a folder named *Liquid Glass showcase*. Or open [`LiquidGlass-Showcase.aep`](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Showcase.aep) (After Effects 2027 or later).

**Every value, layer by layer:** [Exact settings](showcase-settings.md), generated from the saved project.

## How every comp is built
1. **Background:** a solid with **Generate › 4-Color Gradient**. Where noted, its colour points are keyframed so the light drifts. The glass needs colour and detail behind it to look like glass.
2. **Glass shapes:** shape or text layers set to **0% Opacity**. They stay selectable and movable.
3. **Glass layer:** one full-frame **adjustment layer** named *Liquid Glass*, carrying the **Liquid Glass** effect. Pick the shapes in **Shape from layer** and **Layer 2…8**.
   - Shapes in the same glass layer **merge**: they fuse when closer than **Merge** px.
   - For glass that **overlaps** without merging, use one glass layer per shape.
4. **Settings:** start from a look, then change the few values listed for each comp.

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
2. **Glass Widget** (1080×1350): a clear weather card over foliage.
   - Foliage: **Fractal Noise** (Contrast 160, Scale 260), **Tritone** greens, Gaussian Blur 6.
   - Glass: Apple Clear, Lens 45, Edge width 30, Frost 2, Fresnel 0.5.
   - Type: Inter Tight Light / ExtraLight sits *above* the glass layer.
3. **Music Player** (1920×1080): a frosted card over glossy blue and peach waves.
   - Waves: thick blurred strokes. Keep stroke layers at **Position 0,0**, because their path points are comp pixels.
   - Glass: Apple Frost, Frost 26, Edge width 34.
4. **Liquid Merge** (1920×1080): three drops meet, fuse and split.
   - Settings: Apple Clear, **Merge 90**, Edge width 34, **Liquid** on (Viscosity 50, Stretch 25, Ripples 15).
5. **Bubble Pair** (1920×1080): per-layer **Override**.
   - A big clear bubble and a small one merge into one body.
   - The small one's **Override: Layer 2** has Bulge 1, Lens 150, Frost 0 and a light blue tint at 0.3, so it reads as a rounder, tinted drop that still merges.
6. **Glass Bubble** (1080×1350): a full dome lens with a thin rainbow film.
   - Settings: Apple Dome, **Dome 1**, Lens 90, Edge width 60, **Iridescence 0.32**, Iridescence size 30, Fresnel 0.7.
7. **Glass Mark** (1080×1080): a glass letter on black, lit from behind.
   - Settings: Apple Dome, Dome 0.7, **Backlight 0.9**, Main light colour orange (1, 0.55, 0.15), Opposite light colour blue (0.25, 0.5, 1). It glows with nothing behind it.
8. **Fluted Glass** (1080×1350): reeded glass over soft spheres.
   - Spheres: full-frame solids with **Generate › Circle** (feathered edge), so there are no layer bounds to clip a blur.
   - Glass: **Flutes 1**, Flute width 64, Shine 0.9 (the reed highlights and seams follow Shine), Frost 3.
9. **Glass Slabs 3D** (1080×1350): frosted slabs in perspective.
   - The shapes are **3D layers** under a camera. Liquid layers receive them already projected, so no switch is needed.
   - Glass: Apple Frost, Frost 22, **Thickness 22**, Thickness angle 150, a light blue tint.
10. **Glass Ribbons** (1080×1350): thick glossy ribbons.
    - Stroked paths make glass too.
    - Settings: Apple Clear, Merge 40, Edge width 60, Dome 0.8, Lens 110, a green tint at 0.25.
11. **Launch Mark** (1080×1080): a thick prismatic letter inside a frosted disc.
    - Bold black-and-white stripes (Venetian Blinds in a precomp) drift behind the letter only. They are hidden, and set as the letter glass's **Backdrop layer**, so the bands slide through it.
    - Letter: Dome 1, Lens 170, Dispersion 35, Iridescence 0.15.
    - Disc: Apple Frost with Iridescence 0.55.

The marks use an original letter, not a brand logo. Swap in your own artwork.
