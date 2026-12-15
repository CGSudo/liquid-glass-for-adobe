# Liquid Glass showcase: exact settings

Generated from the saved project, so these are the values the comps really use (Liquid Glass for Adobe by CGSudo, tested in After Effects 2027 on Windows).

How to read it:
- **Layers** are listed top to bottom, as in the Timeline.
- **Art layers** sit at **0% Opacity**. They only lend their outline to the glass, and you can still select and move them.
- **Liquid Glass** lists only the controls changed from the effect's defaults, plus the layers in its slots. Anything not listed is at its default.
- **Keyframes** are written as `time → value`.

## Green Discs

1080×1350, 6 s at 30 fps.

### 1. Liquid Glass lower: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = disc lower
- Frost: 0
- Lens: 70
- Edge width: 46
- Shine: 1
- Dispersion: 25
- Brightness: 0
- Vividness: 1.15
- Emboss: 0
- Edge glare: 0.9
- Glare focus: 0.35
- Glare size: 30
- Fresnel: 0.4

### 2. disc lower: Shape

- Position: animated: 0s → 830, 1180, 0, 6s → 780, 1120, 0
- Opacity: 0
- Ellipse Path 1 > Size: 860, 860
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. Liquid Glass upper: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = disc upper
- Frost: 0
- Lens: 70
- Edge width: 46
- Shine: 1
- Dispersion: 25
- Brightness: 0
- Vividness: 1.15
- Emboss: 0
- Edge glare: 0.9
- Glare focus: 0.35
- Glare size: 30
- Fresnel: 0.4

### 4. disc upper: Shape

- Position: animated: 0s → 400, 410, 0, 6s → 450, 450, 0
- Opacity: 0
- Ellipse Path 1 > Size: 940, 940
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. vignette: Solid (blending mode Multiply)

- Position: 540, 675, 0

**Gradient Ramp**

- Start of Ramp: 540, 675
- Start Color: #ffffff (1, 1, 1)
- End of Ramp: 1755, 675
- End Color: #595959 (0.35, 0.35, 0.35)
- Ramp Shape: 2
- Ramp Scatter: 0
- Blend With Original: 0

### 6. light curve: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #6bd975 (0.42, 0.85, 0.46)
- Stroke 1 > Stroke Width: 70
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 40
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 7. field: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: animated: 0s → 160, 120, 6s → 260, 220
- Color 1: #0f3d1f (0.06, 0.24, 0.12)
- Point 2: 960, 260
- Color 2: #05170d (0.02, 0.09, 0.05)
- Point 3: animated: 0s → 120, 1250, 6s → 240, 1120
- Color 3: #246b33 (0.14, 0.42, 0.2)
- Point 4: 1000, 1280
- Color 4: #030d08 (0.01, 0.05, 0.03)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Glass Widget

1080×1350, 6 s at 30 fps.

### 1. Storm with rain: Text

- Position: 540, 930, 0
- Opacity: 85
- Text: font Inter-Regular, size 40, tracking 30, text Storm with rain

### 2. 34°: Text

- Position: 540, 860, 0
- Text: font InterTight-ExtraLight, size 300, tracking -30, text 34°

### 3. Sunday 1 Jan: Text

- Position: 540, 525, 0
- Opacity: 80
- Text: font Inter-Regular, size 34, tracking 20, text Sunday 1 Jan

### 4. 09:16: Text

- Position: 540, 470, 0
- Text: font InterTight-Light, size 132, tracking -20, text 09:16

### 5. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = widget
- Frost: 2
- Lens: 45
- Shine: 1
- Dispersion: 25
- Brightness: 0.04
- Vividness: 1.15
- Emboss: 0
- Edge glare: 0.9
- Glare focus: 0.35
- Glare size: 30
- Fresnel: 0.5

### 6. widget: Shape

- Position: 540, 640, 0
- Opacity: 0
- Rectangle Path 1 > Size: 780, 760
- Rectangle Path 1 > Roundness: 90
- Fill 1 > Color: #ffffff (1, 1, 1)

### 7. vignette: Solid (blending mode Multiply)

- Position: 540, 675, 0

**Gradient Ramp**

- Start of Ramp: 540, 675
- Start Color: #ffffff (1, 1, 1)
- End of Ramp: 1755, 675
- End Color: #737373 (0.45, 0.45, 0.45)
- Ramp Shape: 2
- Ramp Scatter: 0
- Blend With Original: 0

### 8. foliage: Solid

- Position: 540, 675, 0

**Fractal Noise**

- Fractal Type: 1
- Noise Type: 3
- Invert: 0
- Contrast: 160
- Brightness: -10
- Overflow: 4
- Rotation: 0
- Uniform Scaling: 1
- Scale: 260
- Scale Width: 100
- Scale Height: 100
- Offset Turbulence: 540, 675
- Perspective Offset: 0
- Complexity: 5
- Sub Influence (%): 70
- Sub Scaling: 56
- Sub Rotation: 0
- Sub Offset: 0, 0
- Center Subscale: 0
- Evolution: animated: 0s → 0, 6s → 60
- Cycle Evolution: 0
- Cycle (in Revolutions): 1
- Random Seed: 0
- Opacity: 100
- Blending Mode: 2

**Tritone**

- Highlights: #c7eb8c (0.78, 0.92, 0.55)
- Midtones: #296b24 (0.16, 0.42, 0.14)
- Shadows: #030f05 (0.01, 0.06, 0.02)
- Blend With Original: 0

**Gaussian Blur**

- Blurriness: 6
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

## Music Player

1920×1080, 6 s at 30 fps.

### 1. ◁◁      Ⅱ      ▷▷: Text

- Position: 700, 660, 0
- Text: font Inter-Regular, size 40, tracking 0, text ◁◁      Ⅱ      ▷▷

### 2. progress: Shape

- Position: 700, 560, 0
- Opacity: 60
- Rectangle Path 1 > Size: 600, 8
- Rectangle Path 1 > Roundness: 4
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. Jack White: Text

- Position: 520, 474, 0
- Opacity: 70
- Text: font Inter-Regular, size 30, tracking 0, text Jack White

### 4. Old Scratch Blues: Text

- Position: 520, 430, 0
- Text: font InterTight-Medium, size 40, tracking -5, text Old Scratch Blues

### 5. cover art: Solid

- Position: 420, 440, 0

### 6. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = player
- Frost: 26
- Lens: 50
- Edge width: 34
- Shine: 1
- Brightness: 0.08
- Emboss: 0
- Edge glare: 0.8
- Glare focus: 0.3
- Glare size: 24
- Fresnel: 0.35
- Sharp rim: 0.85

### 7. player: Shape

- Position: 700, 540, 0
- Opacity: 0
- Rectangle Path 1 > Size: 760, 420
- Rectangle Path 1 > Roundness: 60
- Fill 1 > Color: #ffffff (1, 1, 1)

### 8. wave peach: Shape

- Position: animated: 0s → 0, 0, 0, 6s → -40, 20, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #ffb88c (1, 0.72, 0.55)
- Stroke 1 > Stroke Width: 180
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 50
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 9. wave blue: Shape

- Position: animated: 0s → 0, 0, 0, 6s → 40, -20, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #1f5cf2 (0.12, 0.36, 0.95)
- Stroke 1 > Stroke Width: 260
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 60
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 10. sky: Solid

- Position: 960, 540, 0

**4-Color Gradient**

- Point 1: animated: 0s → 200, 100, 6s → 320, 160
- Color 1: #dbe6ff (0.86, 0.9, 1)
- Point 2: 1700, 120
- Color 2: #8cb8ff (0.55, 0.72, 1)
- Point 3: 200, 1000
- Color 3: #ffd1b3 (1, 0.82, 0.7)
- Point 4: animated: 0s → 1750, 980, 6s → 1600, 900
- Color 4: #336bf2 (0.2, 0.42, 0.95)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Liquid Merge

1920×1080, 6 s at 30 fps.

### 1. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = drop a
- Layer 2 = drop b
- Layer 3 = drop c
- Frost: 0
- Lens: 60
- Edge width: 34
- Shine: 1
- Dispersion: 25
- Merge: 90
- Brightness: 0
- Vividness: 1.15
- Emboss: 0
- Liquid: on
- Viscosity: 50
- Stretch: 25
- Ripples: 15
- Edge glare: 0.9
- Glare focus: 0.35
- Glare size: 30
- Fresnel: 0.4

### 2. drop c: Shape

- Position: animated: 0s → 960, 160, 0, 2.2s → 960, 420, 0, 4.4s → 1000, 860, 0
- Opacity: 0
- Ellipse Path 1 > Size: 170, 170
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. drop b: Shape

- Position: animated: 0s → 1400, 500, 0, 2.2s → 1060, 520, 0, 4.4s → 1300, 420, 0
- Opacity: 0
- Ellipse Path 1 > Size: 220, 220
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. drop a: Shape

- Position: animated: 0s → 520, 560, 0, 2.2s → 880, 560, 0, 4.4s → 640, 600, 0
- Opacity: 0
- Ellipse Path 1 > Size: 300, 300
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. light: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(2 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 110
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 45
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 6. field: Solid

- Position: 960, 540, 0

**4-Color Gradient**

- Point 1: 200, 120
- Color 1: #ff8cb3 (1, 0.55, 0.7)
- Point 2: 1750, 150
- Color 2: #7399ff (0.45, 0.6, 1)
- Point 3: 200, 980
- Color 3: #ffcc73 (1, 0.8, 0.45)
- Point 4: 1750, 1000
- Color 4: #9973ff (0.6, 0.45, 1)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Bubble Pair

1920×1080, 6 s at 30 fps.

### 1. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = big bubble
- Layer 2 = small bubble
- Frost: 0
- Lens: 60
- Edge width: 50
- Shine: 1
- Dispersion: 25
- Merge: 110
- Brightness: 0
- Vividness: 1.15
- Emboss: 0
- Liquid: on
- Edge glare: 0.9
- Glare focus: 0.35
- Glare size: 30
- Fresnel: 0.4

**Override: Layer 2** (Override ticked)

- Bulge: 1
- Lens: 150
- Frost: 0
- Tint colour: #66ccff (0.4, 0.8, 1)
- Tint amount: 0.3

### 2. small bubble: Shape

- Position: animated: 0s → 1400, 420, 0, 3s → 1150, 500, 0, 6s → 1380, 600, 0
- Opacity: 0
- Ellipse Path 1 > Size: 240, 240
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. big bubble: Shape

- Position: 820, 540, 0
- Opacity: 0
- Ellipse Path 1 > Size: 520, 520
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. light: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(2 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 90
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 40
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 5. field: Solid

- Position: 960, 540, 0

**4-Color Gradient**

- Point 1: 200, 120
- Color 1: #8cc7ff (0.55, 0.78, 1)
- Point 2: 1750, 150
- Color 2: #f5b3db (0.96, 0.7, 0.86)
- Point 3: 200, 980
- Color 3: #fadb99 (0.98, 0.86, 0.6)

## Glass Bubble

1080×1350, 6 s at 30 fps.

### 1. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = bubble
- Frost: 0
- Lens: 60
- Edge width: 60
- Shine: 0.6
- Dispersion: 25
- Brightness: 0
- Vividness: 1.1

### 2. bubble: Shape

- Position: animated: 0s → 540, 880, 0, 3s → 560, 840, 0, 6s → 540, 870, 0
- Opacity: 0
- Ellipse Path 1 > Size: 700, 700
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. meadow: Solid

- Position: 540, 675, 0
- Masks: 1

**Fractal Noise**

- Fractal Type: 1
- Noise Type: 3
- Invert: 0
- Contrast: 220
- Brightness: 0
- Overflow: 4
- Rotation: 0
- Uniform Scaling: 1
- Scale: 70
- Scale Width: 100
- Scale Height: 100
- Offset Turbulence: 540, 675
- Perspective Offset: 0
- Complexity: 4
- Sub Influence (%): 70
- Sub Scaling: 56
- Sub Rotation: 0
- Sub Offset: 0, 0
- Center Subscale: 0
- Evolution: animated: 0s → 0, 6s → 40
- Cycle Evolution: 0
- Cycle (in Revolutions): 1
- Random Seed: 0
- Opacity: 100
- Blending Mode: 2

**Tritone**

- Highlights: #fafae6 (0.98, 0.98, 0.9)
- Midtones: #529e38 (0.32, 0.62, 0.22)
- Shadows: #0a290f (0.04, 0.16, 0.06)
- Blend With Original: 0

### 4. sky: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: 150, 120
- Color 1: #8cbfd1 (0.55, 0.75, 0.82)
- Point 2: 950, 160
- Color 2: #5c99b8 (0.36, 0.6, 0.72)
- Point 3: 150, 1250
- Color 3: #337366 (0.2, 0.45, 0.4)
- Point 4: 950, 1260
- Color 4: #4d8c9e (0.3, 0.55, 0.62)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Glass Mark

1080×1080, 6 s at 30 fps.

### 1. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = mark
- Frost: 0
- Lens: 90
- Edge width: 70
- Shine: 0.6
- Dispersion: 40
- Brightness: 0.05
- Vividness: 1.1
- Emboss: 0
- Sheen: 0.3
- Edge glare: 1
- Glare focus: 0.4
- Glare size: 40
- Fresnel: 0.5
- Dome: 0.7
- Main light colour: #ff8c26 (1, 0.55, 0.15)
- Opposite light colour: #4080ff (0.25, 0.5, 1)
- Backlight: 0.9

### 2. mark: Text

- Position: 540, 800, 0
- Rotation: animated: 0s → -4, 6s → 4
- Opacity: 0
- Text: font InterTight-Black, size 760, tracking 0, text S

### 3. studio: Solid

- Position: 540, 540, 0

**4-Color Gradient**

- Point 1: 540, 300
- Color 1: #0f0f14 (0.06, 0.06, 0.08)
- Point 2: 900, 540
- Color 2: #050508 (0.02, 0.02, 0.03)
- Point 3: 180, 540
- Color 3: #050508 (0.02, 0.02, 0.03)
- Point 4: 540, 1000
- Color 4: #000000 (0, 0, 0)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Fluted Glass

1080×1350, 6 s at 30 fps.

### 1. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = fluted pane
- Lens: 20
- Edge width: 4
- Shine: 0.9
- Dispersion: 18
- Brightness: 0.04
- Vividness: 1.08
- Emboss: 0
- Flutes: 1
- Flute width: 64

### 2. fluted pane: Shape

- Position: 540, 675, 0
- Opacity: 0
- Rectangle Path 1 > Size: 1180, 1450
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. sphere 5: Solid

- Position: 540, 675, 0

**Circle**

- Center: animated: 0s → 860, 1080, 6s → 820, 1110
- Radius: 150
- Edge: 1
- Contextual Slider: 10
- Feather Outer Edge: 105
- Feather Inner Edge: 0
- Invert Circle: 0
- Color: #f7e040 (0.97, 0.88, 0.25)
- Opacity: 100
- Blending Mode: 1

### 4. sphere 4: Solid

- Position: 540, 675, 0

**Circle**

- Center: animated: 0s → 220, 1040, 6s → 260, 1070
- Radius: 130
- Edge: 1
- Contextual Slider: 10
- Feather Outer Edge: 91
- Feather Inner Edge: 0
- Invert Circle: 0
- Color: #c7db33 (0.78, 0.86, 0.2)
- Opacity: 100
- Blending Mode: 1

### 5. sphere 3: Solid

- Position: 540, 675, 0

**Circle**

- Center: animated: 0s → 560, 700, 6s → 520, 730
- Radius: 190
- Edge: 1
- Contextual Slider: 10
- Feather Outer Edge: 133
- Feather Inner Edge: 0
- Invert Circle: 0
- Color: #f7e040 (0.97, 0.88, 0.25)
- Opacity: 100
- Blending Mode: 1

### 6. sphere 2: Solid

- Position: 540, 675, 0

**Circle**

- Center: animated: 0s → 760, 260, 6s → 800, 290
- Radius: 110
- Edge: 1
- Contextual Slider: 10
- Feather Outer Edge: 77
- Feather Inner Edge: 0
- Invert Circle: 0
- Color: #c7db33 (0.78, 0.86, 0.2)
- Opacity: 100
- Blending Mode: 1

### 7. sphere 1: Solid

- Position: 540, 675, 0

**Circle**

- Center: animated: 0s → 260, 320, 6s → 220, 350
- Radius: 150
- Edge: 1
- Contextual Slider: 10
- Feather Outer Edge: 105
- Feather Inner Edge: 0
- Invert Circle: 0
- Color: #f7e040 (0.97, 0.88, 0.25)
- Opacity: 100
- Blending Mode: 1

### 8. haze: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: 100, 100
- Color 1: #d1dbcc (0.82, 0.86, 0.8)
- Point 2: 980, 100
- Color 2: #bdccb8 (0.74, 0.8, 0.72)
- Point 3: 100, 1250
- Color 3: #b3c79e (0.7, 0.78, 0.62)
- Point 4: 980, 1250
- Color 4: #ccd6c2 (0.8, 0.84, 0.76)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Glass Slabs 3D

1080×1350, 6 s at 30 fps.

### 1. Liquid Glass slab 3: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = slab 3
- Frost: 22
- Lens: 50
- Edge width: 40
- Shine: 1
- Brightness: 0.08
- Tint colour: #99c7ff (0.6, 0.78, 1)
- Tint amount: 0.15
- Emboss: 0
- Edge glare: 0.8
- Glare focus: 0.3
- Glare size: 24
- Fresnel: 0.35
- Sharp rim: 0.85
- Thickness: 22
- Thickness angle: 150

### 2. slab 3: Shape (3D)

- Position: 460, 1120, 120
- Z Rotation: -30
- Y Rotation: animated: 0s → -12, 6s → 10
- Opacity: 0
- Rectangle Path 1 > Size: 980, 330
- Rectangle Path 1 > Roundness: 165
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. Liquid Glass slab 2: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = slab 2
- Frost: 22
- Lens: 50
- Edge width: 40
- Shine: 1
- Brightness: 0.08
- Tint colour: #99c7ff (0.6, 0.78, 1)
- Tint amount: 0.15
- Emboss: 0
- Edge glare: 0.8
- Glare focus: 0.3
- Glare size: 24
- Fresnel: 0.35
- Sharp rim: 0.85
- Thickness: 22
- Thickness angle: 150

### 4. slab 2: Shape (3D)

- Position: 640, 820, 60
- Z Rotation: -30
- Y Rotation: animated: 0s → -12, 6s → 10
- Opacity: 0
- Rectangle Path 1 > Size: 980, 330
- Rectangle Path 1 > Roundness: 165
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. Liquid Glass slab 1: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = slab 1
- Frost: 22
- Lens: 50
- Edge width: 40
- Shine: 1
- Brightness: 0.08
- Tint colour: #99c7ff (0.6, 0.78, 1)
- Tint amount: 0.15
- Emboss: 0
- Edge glare: 0.8
- Glare focus: 0.3
- Glare size: 24
- Fresnel: 0.35
- Sharp rim: 0.85
- Thickness: 22
- Thickness angle: 150

### 6. slab 1: Shape (3D)

- Position: 420, 520, 0
- Z Rotation: -30
- Y Rotation: animated: 0s → -12, 6s → 10
- Opacity: 0
- Rectangle Path 1 > Size: 980, 330
- Rectangle Path 1 > Roundness: 165
- Fill 1 > Color: #ffffff (1, 1, 1)

### 7. camera: Camera

- Position: 0, 0, -1500

### 8. blue shadow: Shape

- Position: 560, 640, 0
- Ellipse Path 1 > Size: 420, 260
- Fill 1 > Color: #1f52b3 (0.12, 0.32, 0.7)

**Gaussian Blur**

- Blurriness: 90
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 9. pale: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: 150, 150
- Color 1: #edf5ff (0.93, 0.96, 1)
- Point 2: 950, 150
- Color 2: #d1e6ff (0.82, 0.9, 1)
- Point 3: 150, 1250
- Color 3: #c7dbfa (0.78, 0.86, 0.98)
- Point 4: 950, 1250
- Color 4: #e6f0ff (0.9, 0.94, 1)

## Glass Ribbons

1080×1350, 6 s at 30 fps.

### 1. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = ribbon a
- Layer 2 = ribbon b
- Frost: 0
- Lens: 110
- Edge width: 60
- Shine: 1
- Dispersion: 25
- Merge: 40
- Brightness: 0
- Vividness: 1.15
- Tint colour: #66d959 (0.4, 0.85, 0.35)
- Tint amount: 0.25
- Emboss: 0
- Edge glare: 1
- Glare size: 30
- Fresnel: 0.5
- Dome: 0.8

### 2. ribbon b: Shape

- Position: animated: 0s → 0, 0, 0, 6s → -30, 25, 0
- Opacity: 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 90
- Stroke 1 > Line Cap: 2

### 3. ribbon a: Shape

- Position: animated: 0s → 0, 0, 0, 6s → 30, -20, 0
- Opacity: 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 120
- Stroke 1 > Line Cap: 2

### 4. glow: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #59b34d (0.35, 0.7, 0.3)
- Stroke 1 > Stroke Width: 220
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 120
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 5. mint: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: 100, 100
- Color 1: #dbebd6 (0.86, 0.92, 0.84)
- Point 2: 980, 120
- Color 2: #b8d6b3 (0.72, 0.84, 0.7)
- Point 3: 100, 1250
- Color 3: #6ba866 (0.42, 0.66, 0.4)
- Point 4: 980, 1250
- Color 4: #336b38 (0.2, 0.42, 0.22)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Launch Mark

1080×1080, 6 s at 30 fps.

### 1. Liquid Glass mark: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = mark
- Backdrop layer = stripes
- Frost: 0
- Lens: 170
- Edge width: 90
- Shine: 0.6
- Dispersion: 35
- Brightness: 0.02
- Vividness: 1.1
- Emboss: 0
- Sheen: 0.3
- Edge glare: 1
- Glare focus: 0.6
- Glare size: 20
- Fresnel: 0.6
- Dome: 1
- Iridescence: 0.15
- Iridescence size: 20

### 2. mark: Text

- Position: 540, 760, 0
- Opacity: 0
- Text: font InterTight-Black, size 600, tracking 0, text S

### 3. stripes: Precomp (hidden)

- Position: animated: 0s → 440, 540, 0, 6s → 700, 540, 0

### 4. Liquid Glass disc: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = disc
- Frost: 30
- Lens: 50
- Edge width: 50
- Shine: 1
- Brightness: 0.1
- Emboss: 0
- Edge glare: 0.6
- Glare focus: 0.3
- Glare size: 24
- Fresnel: 0.35
- Sharp rim: 0.85
- Iridescence: 0.55
- Iridescence size: 40

### 5. disc: Shape

- Fill 1 > Color: #ffffff (1, 1, 1)
- Position: 540, 540, 0
- Opacity: 0
- Ellipse Path 1 > Size: 860, 860

### 6. studio: Solid

- Position: 540, 540, 0

**4-Color Gradient**

- Point 1: 540, 100
- Color 1: #f5f5f7 (0.96, 0.96, 0.97)
- Point 2: 1000, 540
- Color 2: #d1d1d6 (0.82, 0.82, 0.84)
- Point 3: 80, 540
- Color 3: #dbdbe0 (0.86, 0.86, 0.88)
- Point 4: 540, 1050
- Color 4: #8c8c94 (0.55, 0.55, 0.58)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

