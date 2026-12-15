---
layout: default
title: Liquid Glass settings for Photoshop, Illustrator and After Effects
description: Every Liquid Glass for Adobe setting, its starting value, how controls interact, and recipes for clear, frosted and merged glass.
permalink: /guide/settings.html
---

# Liquid Glass for Adobe settings

[Product site](../index.html) · [Photoshop](#photoshop) · [Illustrator](#illustrator) · [After Effects](#after-effects) · [Recipes](#recipes)

Reference for version 0.9.0. Lengths are authored in pixels in Photoshop, points in Illustrator, and full-resolution pixels in After Effects. The renderer receives pixels from every host. Angles are in degrees. Defaults below are the shared **Liquid Glass** look unless a host exception is listed. A newly created Photoshop glass can scale Edge width and Frost to the source. Existing documents use their saved values.

## Photoshop

Select one or more shape or text layers and click **Make Glass**. Use all [shared controls](#shared-controls) and [additional optics](#additional-optics) from the panel. **Looks** applies a material while retaining Edge width and Merge. Save a custom look to reuse group settings. **Reset** reapplies the first look. Use **Add strokes, glows & shadows…** for native Layer Styles on the source.

In a multi-source glass, **Liquid merge** allows nearby shapes to fuse. It defaults on and retains the saved **Merge** distance when switched off. **Letters** reports separate letter outlines for text. Select one source in the glass group to change its [shape override](#overrides).

## Illustrator

Select a shape, group, or text and choose **Effect › Stylize › Liquid Glass**. Reopen it from **Appearance** or **Object › Edit Liquid Glass**. Use the [shared controls](#shared-controls) in points. Drawn strokes can become part of the glass shape. Illustrator Appearance also provides native strokes and effects. **Looks**, saved looks, and **Reset** work as described for Photoshop. **Preview** shows edits on the artboard, and **Refresh** reads the latest backdrop. A group exposes **Liquid merge** and **Merge distance**. To edit a [shape override](#overrides), select a member of the glass group and open its settings, then click **OK**.

## After Effects

Apply **Effects › CGSudo › Liquid Glass** to a layer with visible pixels. The effect normally moves to an adjustment layer above the source. The source stays editable and provides the shape. The adjustment layer reads the composite underneath. Use the [shared controls](#shared-controls), [additional optics](#additional-optics), and the host-specific controls below. The native Effect Controls include settings beyond the Glass Studio panel. Use **Look** to apply and keyframe a preset at the current time while retaining Edge width and Merge.

### Shape and layer controls

| Setting | Default | What it does |
| --- | --- | --- |
| Shape | Rounded rectangle | Chooses a built-in rounded rectangle, ellipse, or pill when no layer supplies the outline. |
| Center | 50%, 50% | Positions the built-in shape in the composition. |
| Width / Height | 800 / 400 px | Size of the built-in shape. |
| Corner radius | 80 px | Rounds a built-in rectangle. |
| Rotation | 0° | Rotates the built-in shape around its center. |
| Shape from layer | Unassigned | Uses the chosen layer's alpha and position as the primary glass outline. The automatic setup assigns the original layer. |
| Use clip alpha as shape | Off | Uses the input clip's transparency as the outline. |
| Backdrop layer | Unassigned | Supplies the scene to refract when using a manual or legacy backdrop. The normal adjustment-layer path reads the composite below. |
| Add second shape | Off | Adds another built-in shape to the same glass. Its Shape, Center, Width, Height, Corner radius and Rotation default to Ellipse, 50%/75%, 300 px, 300 px, 80 px and 0°. |
| + Add layer / Layer 2–8 | Empty | Adds layer outlines to the group, up to eight sources including Shape from layer. Change **Merge** to control the reach of a bridge. |
| Liquid letters | Off | Allows nearby letters to fuse. Enable it for text where letters should flow together. |
| Light follows motion | Off | Turns the light as the built-in shape moves. |
| Wobble / Wobble speed | 0 / 1 | Adds time-based edge undulation and controls its speed. |

### Liquid motion

The **Liquid** switch starts off. Turn it on to deform moving source shapes or built-in geometry. The legacy backdrop-layer path skips Liquid motion.

| Setting | Default | What it does |
| --- | --- | --- |
| Liquid amount | 100% | Scales the overall motion response. |
| Viscosity | 45 | Higher values damp bouncing. |
| Surface tension | 50 | Higher values make the stretched shape spring back faster. |
| Stretch | 30 | Elongates the glass along its path and narrows it across that path. |
| Tail | 40 | Lets the trailing side drag behind. |
| Ripples | 25 | Adds edge waves as the glass settles. |

### Liquid Glass Brightness

This separate After Effects effect builds a mask from Rec.709 luma multiplied by input alpha. The main glass styling controls still apply.

| Setting | Default | What it does |
| --- | --- | --- |
| Threshold | 0.5 | Moves the cutoff toward brighter or darker pixels. |
| Softness | 1 | Feathers the cutoff. Use 0 for a hard cut. With Threshold 0.5 and Softness 1, coverage follows luma directly. |
| Invert | Off | Reverses brightness coverage before alpha is applied, preserving transparent areas. |

## Shared controls

### Lens, light and colour

| Setting | Default | What it does |
| --- | --- | --- |
| Frost | 4 | Blurs artwork through the glass. The blur radius is half the Frost value at render scale. |
| Lens / Lens strength / Lens bend | 60 | Changes how far the lens displaces the backdrop. Use 0 for an undistorted window when other distortion is off. |
| Edge width | 16 (AE starts at 30) | Sets the width of the curved, refracting rim. |
| Shine | 0.75 | Controls the strength of specular highlights. |
| Edge softness | 40 | Controls the transition from the rim into the middle. |
| Merge / Merge distance | 24 | Sets the reach of a liquid bridge. A distance of 0 removes smoothing between members. |
| Direction / Light direction | −45° | Positions the main light. At 0° it is at the top. |
| Brightness | 0.02 | Lightens or darkens the image seen through the glass. |
| Vividness | 1.15 | Controls saturation. At 1, saturation is unchanged. |
| Tint colour | White | Sets the colour mixed into the glass body. |
| Tint amount | 0 | Controls how strongly Tint colour shows. |
| Dispersion / Rainbow edge | 20 | Separates the refracted colour channels to form a prismatic fringe. |
| Emboss / Edge bevel | 0 | Adds a light side and dark side to the curved edge. |
| Rim line | 0.9 | Sets the width of the bright outer hairline. |
| Glass type / Refractive index | 1.5 | Sets how readily light bends. At 1.0, normal refraction is neutral. At 2.4 the material is diamond-like. |
| Sheen / Surface sheen | 1 | Adjusts the soft highlight across the bevel. |

### Effects

Each effect has a controlling value. A zero value for Darkness, Amount, or Width switches off its effect. In Photoshop and Illustrator the effect switches set the same controlling values.

| Setting | Default | What it does |
| --- | --- | --- |
| Drop shadow · Darkness | 0 (AE starts at 0.25) | Sets the shadow opacity. |
| Drop shadow · Softness / Blur | 24 | Softens the shadow's edge. |
| Drop shadow · Drop | 8 | Shifts the shadow down. Negative values shift it up. |
| Dim background · Amount | 0 | Darkens the artwork behind and around the outline. |
| Dim background · Spread | 40 | Sets how far the dimming fades outside the glass. |
| Inner glow · Amount | 0 | Sets the strength of the inward glow. |
| Inner glow · Size | 12 | Sets how far the glow extends inside the edge. |
| Inner glow · Colour | White | Colours the inward glow. |
| Inner glow · Blend mode | Normal | Chooses Normal, Screen, Overlay, Soft light, Add, or Multiply. Screen and Add lift highlights. Multiply can shade the edge. |
| Stroke · Width | 0 | Draws a border inside the edge. |
| Stroke · Fill | Solid colour | Switches between a solid stroke and a directional gradient. |
| Stroke · Colour / Opacity | White / 1 | Sets the solid stroke or the start of a gradient. |
| Stroke · End colour / End opacity | White / 0.2 | Sets the far end of a gradient stroke. |
| Stroke · Angle | −45° | Rotates the gradient. At 0° the start colour is at the top. |
| Film grain · Amount / Size | 0 / 1.5 | Controls the strength and size of grain. |
| Film grain · Film size (Photoshop and Illustrator) | Unselected | Uses document width to set Grain size from Super 8, 16 mm, 35 mm, 6×6 or 4×5. Smaller film formats give larger grain. |

## Additional optics

These controls are exposed in Photoshop and After Effects. Illustrator can carry the same engine values in looks. Its Shape override exposes Bulge for individual members.

| Setting | Default | What it does |
| --- | --- | --- |
| Dome / Full-shape lens | 0 | Extends curvature into the middle. At 1 the whole shape acts as a lens. |
| Thickness / Side thickness | 0 | Adds a visible glass side wall. |
| Thickness angle / Side angle | 135° | Points the side wall toward the bottom right at the default angle. |
| Edge glare | 0.85 | Lifts the underlying colour in two rim highlights. |
| Glare focus | 0.35 | Tightens the highlights from a wash into distinct peaks. |
| Glare size / Glare reach | 24 | Sets how far the glare reaches inward. |
| Fresnel / Edge Fresnel | 0.4 | Brightens the outer grazing edge toward white. |
| Sharp rim / Clear rim | 0 | Lets the rim sample a sharp backdrop while the middle stays frosted. |
| Main light colour / Opposite light colour | White / White | Colours the direct and opposite highlights. |
| Backlight / Edge backlight | 0 | Brings light colour into the rim over dark artwork. |
| Iridescence / Rainbow sheen | 0 | Adds a thin-film colour shift at the edge. |
| Iridescence size / Rainbow width | 10 | Sets how far the thin-film rainbow reaches inward. |
| Flutes / Reeded flutes | 0 | Adds repeating cylindrical refraction. |
| Flute width | 24 | Sets the spacing of the repeating strips. |
| Flute angle | 0° | Rotates the strips. At 0° the strips are vertical. |

## Overrides

**Shape override** in Photoshop and Illustrator and **Override** per layer in After Effects start off. When enabled, each member can set **Bulge** (local dome), **Lens** (local refraction), **Frost** (local blur), **Tint colour**, and **Tint amount**. Shared group controls still determine the rest of the material. At a merge, local optics blend across the bridge. Disabling an override returns the member to the group look.

Photoshop and Illustrator initialize override optics from the group. After Effects' native override controls start at Bulge 0, Lens 80, Frost 3, white Tint colour, and Tint amount 0. Check these values when enabling an override to change a single property.

## How settings interact

- **Frost and Lens strength.** Frost blurs the sampled backdrop. Lens shifts where the pixels are sampled. Strong Frost can hide fine refraction and dispersion. Reduce Frost or raise Sharp rim to keep the bend legible.
- **Liquid merge and Merge distance.** The Photoshop and Illustrator toggle controls whether the merge distance is used. Turn it off to separate the members and keep their saved distance. In After Effects, reduce Merge to 0 to remove smooth bridging, or use separate glass groups for overlapping independent layers.
- **Overrides and group settings.** Set the common Edge width, lighting, and effects on the group. Override individual members only where the optics need to differ. Multiple distinct overrides can cost more to render.
- **Edge width and Dome.** Edge width sets the curved rim's scale. As Dome rises, bending reaches into the center. At high Dome the whole shape reads as a droplet. For a flat center, reduce Dome and tune Edge width.
- **Tint, glow, and stroke.** Tint colour needs Tint amount above 0. Glow needs Amount above 0. Gradient end values and Angle need a nonzero stroke with Gradient fill.

## Recipes

- **Clear floating panel.** Start with **Apple Clear**. Keep Frost at 0 and raise Edge width until the background bend reads. Add a restrained drop shadow.
- **Soft frosted card.** Use **Frosted** or **Apple Frost**. Try Frost 18–24 and Lens 30–50. In Photoshop or After Effects, use Sharp rim around 0.85 for crisp edges and a soft center.
- **Two droplets, one clear and one frosted.** Put two circles in one glass group, set Merge to 24, and bring their edges close. Give one member an override with Frost 0 and the other Frost 20. Raise Bulge on both to push the bend toward the center.
- **Icy lettering.** Start with **Ice**. Keep letters separate, then adjust Tint amount and Inner glow to suit the backdrop.

[AI handoff](../llms-full.txt) · [Project source](https://github.com/CGSudo/liquid-glass-for-adobe)
