# Liquid Group + Apple-grade glass: design (2026-12-14)

## Why
The owner's verdict on the 0.8.x After Effects work:
- separate glass layers don't merge;
- the glass looks cheap;
- the timeline fills with helper layers.

Goal: one glass layer that turns any number of art layers into one liquid body that merges like Apple's icons and blobs. Global settings, with per-layer overrides. Then reproduce the owner's 9 references exactly, as presets and templates.

## The references and what each needs
| # | Reference | What makes it work | Have it? |
|---|---|---|---|
| 1 | Green "8k liquid wallpaper": thick glossy glass ribbons on a soft gradient | glass along curves/strokes, strong rim glare, refraction of a smooth gradient | partly: needs edge glare, works on stroked shapes |
| 2 | Dark green overlapping glass discs | big clear discs, thin bright rim, overlaps merge/refract each other | needs merge in AE, edge glare |
| 3 | Glass weather widget over a plant photo | clear (almost no frost) card, thin rim, white thin type | yes, needs sharp-rim tuning |
| 4 | Glass bubble with flowers inside | full **dome** lens (whole surface refracts, rim flips/magnifies), thin-film **rainbow**, specular dots | **no**: lens reach is capped past 24 px; no iridescence |
| 5 | Frosted music-player card over glossy blue waves | frosted centre with a **sharp clear rim**, bright thick rim light | needs "sharp rim, frosted middle" |
| 6 | Blue frosted glass slabs in 3D perspective, visible thickness | glass on **3D layers** (toggle), fake thickness side | **no**: untested with 3D, no thickness |
| 7 | Fluted (reeded) glass over yellow spheres | repeating cylinder lenses inside the shape | **no**: new pattern |
| 8 | WWDC26 glass Apple logo on black, orange/blue backlight | glass that carries its own **coloured rim light** when there is nothing behind | **no**: lights are white only |
| 9 | Apple Launch logo: chrome-glass logo inside a frosted disc with a rainbow halo, 7 s | thick high-IOR glass over a hidden moving black/white **stripe backdrop** (sliding bands + rainbow caustics), disc with iridescent rim | backdrop layer exists; needs dome lens, iridescence, strong dispersion |

Public reconstructions studied:
- Liquid Glass Studio, `iyinchao/liquid-glass-studio`;
- kube.io "Liquid Glass in CSS/SVG";
- Aave, "Building Glass for the Web".

Apple's own shader is not public. What they share:
- polynomial smooth-min merge;
- a glare that follows the edge normal, with two opposite peaks;
- a Fresnel lift toward white at the rim;
- a sharp refracted rim over a frosted interior;
- an iOS 27 "dark edge";
- a spring-follow motion.

## Design

### 1. One glass layer: Liquid Group (After Effects)
- **Where it lives:** the existing effect, on one adjustment layer kept on top. It gains a **Liquid layers** group with 8 layer slots, plus the current "Shape from layer" as the first.
- **One body:** every slot's art (0% opacity, still selectable) is fused with a smooth union (**Merge** = k px) into one mask. One engine pass renders it, so shapes merge, bridge and split like liquid.
- **Bubble sizes:** a smaller blob next to a bigger one reads as a smaller bubble, because the dome height follows each part's own size (the distance field does this already).
- **Overrides:** per slot, **Override** plus Bulge (dome height), Lens, Frost and Tint.
  - Inside the merged body, each pixel takes the settings of the slot whose shape is nearest, blended smoothly across bridges.
  - Engine: optional per-pixel maps for those four values.
- **Categories:** several Liquid Group layers per comp (icons, cards, …). Each has its own preset (Look).
- **Dropping the effect on a layer:** today's conversion stays. If a Liquid Group adjustment layer already sits above, the layer is added to its next free slot rather than getting its own glass layer.

### 2. Apple-grade look (engine, shared by Photoshop, Illustrator, After Effects)
New params, appended (never reordered):
- **Edge glare:** a highlight that runs round the rim following the normal angle, with two opposite peaks, a convergence, and a lift in lightness and colour intensity. It replaces the "plastic" bevel feel.
- **Fresnel:** a white lift near the edge, range and hardness.
- **Sharp rim:** the rim refracts the sharp backdrop and only the interior is frosted.
- **Dome:** turns off the 24 px lens taper and makes the height a sphere/squircle over the whole shape. Needed for bubbles, orbs, logo.
- **Iridescence:** a thin-film rainbow at the rim, with amount and width.
- **Light colours:** a colour for each of the two lights, for the WWDC glass on black.
- **Dark edge:** the iOS 27 thin dark line.
- **Fluted:** repeating cylinder lenses inside the shape; count, angle, strength.
- **Thickness:** a fake extruded side on one edge, for the 3D slabs.

### 3. 3D layers (toggle)
"3D" makes the group read each slot through the comp camera, as AE composites it. Needs a test first: does a smart layer checkout of a 3D layer arrive camera-projected? If not, map through the existing camera backdrop matrix (`CameraBackdropMap`).

### 4. References → presets and templates
Each reference becomes a **Look** preset plus a template comp that recreates it:
- Apple-website-style gradient backgrounds (soft mesh gradients, the macOS Tahoe palette) or a photo;
- Inter / Inter Tight type.

Each is checked side by side with the reference frame.

## Phases (each verified with renders before the next)
- **A.** Liquid Group (slots + merge, one pass) and the engine look upgrades (glare, Fresnel, sharp rim, dome). Refs 2, 3 and 5.
- **B.** Overrides (per-pixel maps), iridescence, light colours. Refs 4 and 8.
- **C.** Fluted, thickness, 3D toggle. Refs 6 and 7.
- **D.** Ref 1 (ribbons), ref 9 (Apple Launch: stripe backdrop, dome logo, iridescent disc, motion), plus the template pack.

## Risks
- **New engine params change Photoshop and Illustrator too.** They are appended and default off, so old documents look the same. Their panels can ship the new controls later.
- **Per-pixel overrides add memory:** 4 float maps over the glass bounds, only when an override is on.
- **3D depends on what After Effects gives smart checkouts;** test first.
- **"Exact" match:** the references include AI images and practical glass (Apple TV). We match the look, not their pixels.
