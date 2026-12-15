# Showcase: exact settings: exact settings

Generated from the saved project, so these are the values the comps really use (Liquid Glass for Adobe by CGSudo, tested in After Effects 2027 on Windows).

How to read it:
- **Layers** are listed top to bottom, as in the Timeline.
- **Art layers** sit at **0% Opacity**. They only lend their outline to the glass, and you can still select and move them.
- **Liquid Glass** lists only the controls changed from the effect's defaults, plus the layers in its slots. Anything not listed is at its default.
- **Keyframes** are written as `time → value`.

## Green Discs

1080×1350, 6 s at 30 fps.

### 1. Controls: Solid

- Position: 540, 675, 0
- Opacity: 0

**Disc drift (%)**

- Slider: 100

### 2. Liquid Glass lower: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = disc lower
- Frost: 0
- Lens: 70
- Edge width: 46
- Shine: 1
- Dispersion: 25
- Brightness: 0
- Vividness: 1.15

### 3. disc lower: Shape

- Position: animated: 0s → 830, 1180, 0, 6s → 780, 1120, 0 expr
- Opacity: 0
- Ellipse Path 1 > Size: 860, 860
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. Liquid Glass upper: Adjustment layer (glass)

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

### 5. disc upper: Shape

- Position: animated: 0s → 400, 410, 0, 6s → 450, 450, 0 expr
- Opacity: 0
- Ellipse Path 1 > Size: 940, 940
- Fill 1 > Color: #ffffff (1, 1, 1)

### 6. vignette: Solid (blending mode Multiply)

- Position: 540, 675, 0

**Gradient Ramp**

- Start of Ramp: 540, 675
- Start Color: #ffffff (1, 1, 1)
- End of Ramp: 1755, 675
- End Color: #595959 (0.35, 0.35, 0.35)
- Ramp Shape: 2
- Ramp Scatter: 0
- Blend With Original: 0

### 7. light curve: Shape

- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #6bd975 (0.42, 0.85, 0.46)
- Stroke 1 > Stroke Width: 70
- Stroke 1 > Line Cap: 2
- Position: 0, 0, 0

**Gaussian Blur**

- Blurriness: 40
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 8. field: Solid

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

### 1. Controls: Solid

- Position: 540, 675, 0
- Opacity: 0

**Weather drift (deg/s)**

- Slider: 10

### 2. Storm with rain: Text

- Position: 540, 930, 0
- Opacity: 85
- Text: font Inter-Regular, size 40, tracking 30, text Storm with rain

### 3. 34°: Text

- Position: 540, 860, 0
- Text: font InterTight-ExtraLight, size 300, tracking -30, text 34°

### 4. Sunday 1 Jan: Text

- Position: 540, 525, 0
- Opacity: 80
- Text: font Inter-Regular, size 34, tracking 20, text Sunday 1 Jan

### 5. 09:16: Text

- Position: 540, 470, 0
- Text: font InterTight-Light, size 132, tracking -20, text 09:16

### 6. Liquid Glass: Adjustment layer (glass)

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

### 7. widget: Shape

- Position: 540, 640, 0
- Opacity: 0
- Rectangle Path 1 > Size: 780, 760
- Rectangle Path 1 > Roundness: 90
- Fill 1 > Color: #ffffff (1, 1, 1)

### 8. vignette: Solid (blending mode Multiply)

- Position: 540, 675, 0

**Gradient Ramp**

- Start of Ramp: 540, 675
- Start Color: #ffffff (1, 1, 1)
- End of Ramp: 1755, 675
- End Color: #737373 (0.45, 0.45, 0.45)
- Ramp Shape: 2
- Ramp Scatter: 0
- Blend With Original: 0

### 9. foliage: Solid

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
- Evolution: 0 (expression)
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

### 1. Controls: Solid

- Position: 960, 540, 0
- Opacity: 0

**Player progress (%)**

- Slider: animated: 0s → 0, 6s → 85

### 2. playhead: Shape

- Position: 400, 560, 0 (expression)
- Ellipse Path 1 > Size: 16, 16
- Fill 1 > Color: #ffffff (1, 1, 1)

### 3. ◁◁      Ⅱ      ▷▷: Text

- Position: 700, 660, 0
- Text: font Inter-Regular, size 40, tracking 0, text ◁◁      Ⅱ      ▷▷

### 4. progress: Shape

- Position: 700, 560, 0
- Opacity: 60
- Rectangle Path 1 > Size: 600, 8
- Rectangle Path 1 > Roundness: 4
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. Jack White: Text

- Position: 520, 474, 0
- Opacity: 70
- Text: font Inter-Regular, size 30, tracking 0, text Jack White

### 6. Old Scratch Blues: Text

- Position: 520, 430, 0
- Text: font InterTight-Medium, size 40, tracking -5, text Old Scratch Blues

### 7. cover art: Solid

- Position: 420, 440, 0

### 8. Liquid Glass: Adjustment layer (glass)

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

### 9. player: Shape

- Position: 700, 540, 0
- Opacity: 0
- Rectangle Path 1 > Size: 760, 420
- Rectangle Path 1 > Roundness: 60
- Fill 1 > Color: #ffffff (1, 1, 1)

### 10. wave peach: Shape

- Position: animated: 0s → 0, 0, 0, 6s → -40, 20, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #ffb88c (1, 0.72, 0.55)
- Stroke 1 > Stroke Width: 180
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 50
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 11. wave blue: Shape

- Position: animated: 0s → 0, 0, 0, 6s → 40, -20, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #1f5cf2 (0.12, 0.36, 0.95)
- Stroke 1 > Stroke Width: 260
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 60
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 12. sky: Solid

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

### 1. Controls: Solid

- Position: 960, 540, 0
- Opacity: 0

**Merge cycle speed (%)**

- Slider: 100

### 2. Liquid Glass: Adjustment layer (glass)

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

### 3. drop c: Shape

- Position: animated: 0s → 960, 160, 0, 2.2s → 960, 420, 0, 4.4s → 1000, 860, 0 expr
- Opacity: 0
- Ellipse Path 1 > Size: 170, 170
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. drop b: Shape

- Position: animated: 0s → 1400, 500, 0, 2.2s → 1060, 520, 0, 4.4s → 1300, 420, 0 expr
- Opacity: 0
- Ellipse Path 1 > Size: 220, 220
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. drop a: Shape

- Position: animated: 0s → 520, 560, 0, 2.2s → 880, 560, 0, 4.4s → 640, 600, 0 expr
- Opacity: 0
- Ellipse Path 1 > Size: 300, 300
- Fill 1 > Color: #ffffff (1, 1, 1)

### 6. light: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(2 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 110
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 45
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 7. field: Solid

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

### 1. Controls: Solid

- Position: 960, 540, 0
- Opacity: 0

**Orbit speed (%)**

- Slider: 100

**Closest approach (px)**

- Slider: 330

**Merge reach (px)**

- Slider: 24

### 2. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = big bubble
- Layer 2 = small bubble
- Frost: 0
- Lens: 60
- Edge width: 50
- Shine: 1
- Dispersion: 25
- Merge: 24 (expression)
- Brightness: 0
- Vividness: 1.15
- Emboss: 0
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

### 3. small bubble: Shape

- Position: 1400, 420, 0 (expression)
- Opacity: 0
- Ellipse Path 1 > Size: 240, 240
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. big bubble: Shape

- Position: 820, 540, 0
- Opacity: 0
- Ellipse Path 1 > Size: 520, 520
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. light: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(2 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 90
- Stroke 1 > Line Cap: 2

**Gaussian Blur**



### 6. field: Solid

- Position: 960, 540, 0

**4-Color Gradient**

- Point 1: 200, 120
- Color 1: #8cc7ff (0.55, 0.78, 1)
- Point 2: 1750, 150
- Color 2: #f5b3db (0.96, 0.7, 0.86)
- Point 3: 200, 980
- Color 3: #fadb99 (0.98, 0.86, 0.6)
- Point 4: 1750, 1000
- Color 4: #807afa (0.5, 0.48, 0.98)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Glass Bubble

1080×1350, 6 s at 30 fps.

### 1. Controls: Solid

- Position: 540, 675, 0
- Opacity: 0

**Bubble bob (%)**

- Slider: 100

### 2. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = bubble
- Frost: 0
- Lens: 60
- Edge width: 60
- Shine: 0.6
- Dispersion: 25
- Brightness: 0
- Vividness: 1.1
- Emboss: 0
- Sheen: 0
- Edge glare: 1
- Glare focus: 0.7
- Glare size: 20
- Fresnel: 0.3
- Dome: 0.8
- Iridescence: 0.32
- Iridescence size: 30

### 3. bubble: Shape

- Position: animated: 0s → 540, 880, 0, 3s → 560, 840, 0, 6s → 540, 870, 0 expr
- Opacity: 0
- Ellipse Path 1 > Size: 700, 700
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. meadow: Solid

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

### 5. sky: Solid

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

### 1. Controls: Solid

- Position: 540, 540, 0
- Opacity: 0

**Sweep speed (%)**

- Slider: 100

**Sweep travel (px)**

- Slider: 295

**Brightness**

- Slider: 0.05

**Lens strength**

- Slider: 90

### 2. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = mark
- Backdrop layer = Amber and blue (hidden backdrop)
- Frost: 0
- Lens: 90 (expression)
- Edge width: 70
- Shine: 0.6
- Dispersion: 40
- Brightness: 0.05 (expression)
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
- Backlight: 0.35

### 3. mark: Text

- Position: 540, 800, 0
- Opacity: 0
- Text: font InterTight-Black, size 760, tracking 0, text S

### 4. Amber and blue (hidden backdrop): Shape (hidden)

- Group 2 > Contents > Fill 1 > Color: #145cff (0.08, 0.36, 1)
- Group 3 > Contents > Rectangle Path 1 > Size: 1080, 1080
- Group 3 > Contents > Rectangle Path 1 > Position: 540, 540
- Group 3 > Contents > Rectangle Path 1 > Roundness: 0
- Group 3 > Contents > Fill 1 > Color: #040507 (0.016, 0.018, 0.028)
- Position: 0, 0, 0
- Rectangle Path 1 > Size: 200, 1500
- Rectangle Path 1 > Position: 835, 540 (expression)
- Rectangle Path 1 > Roundness: 60
- Fill 1 > Color: #f76113 (0.97, 0.38, 0.075)
- Group 2 > Contents > Rectangle Path 1 > Size: 200, 1500
- Group 2 > Contents > Rectangle Path 1 > Position: 245, 540 (expression)
- Group 2 > Contents > Rectangle Path 1 > Roundness: 60

**Gaussian Blur**

- Blurriness: 65
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 5. dark studio: Solid

- Position: 540, 540, 0

## Fluted Glass

1080×1350, 6 s at 30 fps.

### 1. Controls: Solid

- Position: 540, 675, 0
- Opacity: 0

**Vase travel (px)**

- Slider: 580

**Speed (%)**

- Slider: 100

**Flute width (px)**

- Slider: 54

**Flute strength**

- Slider: 1

### 2. door frame: Shape

- Position: 730, 675, 0
- Rectangle Path 1 > Size: 566, 20
- Rectangle Path 1 > Position: 0, -555
- Rectangle Path 1 > Roundness: 2
- Fill 1 > Color: #543824 (0.33, 0.22, 0.14)
- Group 2 > Contents > Rectangle Path 1 > Size: 566, 20
- Group 2 > Contents > Rectangle Path 1 > Position: 0, 555
- Group 2 > Contents > Rectangle Path 1 > Roundness: 2
- Group 2 > Contents > Fill 1 > Color: #543824 (0.33, 0.22, 0.14)
- Group 3 > Contents > Rectangle Path 1 > Size: 20, 1110
- Group 3 > Contents > Rectangle Path 1 > Position: -265, 0
- Group 3 > Contents > Rectangle Path 1 > Roundness: 2
- Group 3 > Contents > Fill 1 > Color: #543824 (0.33, 0.22, 0.14)
- Group 4 > Contents > Rectangle Path 1 > Size: 20, 1110
- Group 4 > Contents > Rectangle Path 1 > Position: 265, 0
- Group 4 > Contents > Rectangle Path 1 > Roundness: 2
- Group 4 > Contents > Fill 1 > Color: #543824 (0.33, 0.22, 0.14)

### 3. Liquid Glass: Adjustment layer (glass)

**Liquid Glass**

- Shape from layer = reeded cabinet door
- Lens: 20
- Edge width: 4
- Shine: 0.9
- Dispersion: 18
- Brightness: 0.04
- Vividness: 1.08
- Emboss: 0

### 4. reeded cabinet door: Shape

- Position: 730, 675, 0
- Opacity: 0
- Rectangle Path 1 > Size: 530, 1110
- Rectangle Path 1 > Roundness: 4
- Fill 1 > Color: #ffffff (1, 1, 1)

### 5. coral vase: Shape

- Position: 185, 815, 0 (expression)
- Path 1 > Path: path(8 points)
- Fill 1 > Color: #d94536 (0.85, 0.27, 0.21)

### 6. cream shelf 3: Shape

- Position: 540, 1253, 0
- Rectangle Path 1 > Size: 1080, 16
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #f5e3bf (0.96, 0.89, 0.75)

### 7. shelf shadow 3: Shape

- Position: 540, 1262, 0
- Rectangle Path 1 > Size: 1080, 38
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #a1805c (0.63, 0.5, 0.36)

### 8. cream shelf 2: Shape

- Position: 540, 823, 0
- Rectangle Path 1 > Size: 1080, 16
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #f5e3bf (0.96, 0.89, 0.75)

### 9. shelf shadow 2: Shape

- Position: 540, 832, 0
- Rectangle Path 1 > Size: 1080, 38
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #a1805c (0.63, 0.5, 0.36)

### 10. cream shelf 1: Shape

- Position: 540, 393, 0
- Rectangle Path 1 > Size: 1080, 16
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #f5e3bf (0.96, 0.89, 0.75)

### 11. shelf shadow 1: Shape

- Position: 540, 402, 0
- Rectangle Path 1 > Size: 1080, 38
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #a1805c (0.63, 0.5, 0.36)

### 12. cream cabinet: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: 100, 100
- Color 1: #eddbb8 (0.93, 0.86, 0.72)
- Point 2: 980, 100
- Color 2: #cfb58f (0.81, 0.71, 0.56)
- Point 3: 100, 1250
- Color 3: #dec49e (0.87, 0.77, 0.62)
- Point 4: 980, 1250
- Color 4: #b89973 (0.72, 0.6, 0.45)
- Blend: 100
- Jitter: 0
- Opacity: 100
- Blending Mode: 1

## Glass Slabs 3D

1080×1350, 6 s at 30 fps.

### 1. Controls: Solid

- Position: 540, 675, 0
- Opacity: 0

**Build progress (%)**

- Slider: animated: 0s → 0, 3.2s → 100

**Tread stagger (%)**

- Slider: 21

**Camera orbit (deg)**

- Slider: 25

**Thickness (px)**

- Slider: 22

### 2. Liquid Glass tread 1: Adjustment layer (glass)

- Opacity: 0 (expression)

**Liquid Glass**

- Shape from layer = tread 1
- Frost: 22
- Lens: 50
- Edge width: 28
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
- Thickness: 22 (expression)
- Thickness angle: 150

### 3. tread 1: Shape (3D)

- Position: 800, 720, -240 (expression)
- Opacity: 0
- Rectangle Path 1 > Size: 620, 218
- Rectangle Path 1 > Roundness: 12
- Fill 1 > Color: #ffffff (1, 1, 1)

### 4. Liquid Glass tread 2: Adjustment layer (glass)

- Opacity: 0 (expression)

**Liquid Glass**

- Shape from layer = tread 2
- Frost: 22
- Lens: 50
- Edge width: 28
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
- Thickness: 22 (expression)
- Thickness angle: 150

### 5. tread 2: Shape (3D)

- Position: 800, 590, 0 (expression)
- Opacity: 0
- Rectangle Path 1 > Size: 620, 218
- Rectangle Path 1 > Roundness: 12
- Fill 1 > Color: #ffffff (1, 1, 1)

### 6. Liquid Glass tread 3: Adjustment layer (glass)

- Opacity: 0 (expression)

**Liquid Glass**

- Shape from layer = tread 3
- Frost: 22
- Lens: 50
- Edge width: 28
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
- Thickness: 22 (expression)
- Thickness angle: 150

### 7. tread 3: Shape (3D)

- Position: 800, 460, 240 (expression)
- Opacity: 0
- Rectangle Path 1 > Size: 620, 218
- Rectangle Path 1 > Roundness: 12
- Fill 1 > Color: #ffffff (1, 1, 1)

### 8. camera: Camera

- Position: -40.64, 55, -1437.135 (expression)

### 9. stringer 2 edge 8: Shape (3D)

- Position: 780, 882.5, -349
- Rectangle Path 1 > Size: 52, 85
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 10. stringer 2 edge 7: Shape (3D)

- Position: 780, 795, 0
- Rectangle Path 1 > Size: 52, 744.852
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 11. stringer 2 edge 6: Shape (3D)

- Position: 780, 622.5, 349
- Rectangle Path 1 > Size: 52, 85
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 12. stringer 2 edge 5: Shape (3D)

- Position: 780, 580, 234.5
- Rectangle Path 1 > Size: 52, 229
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #4d5461 (0.3, 0.33, 0.38)

### 13. stringer 2 edge 4: Shape (3D)

- Position: 780, 645, 120
- Rectangle Path 1 > Size: 52, 130
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 14. stringer 2 edge 3: Shape (3D)

- Position: 780, 710, 0
- Rectangle Path 1 > Size: 52, 240
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #4d5461 (0.3, 0.33, 0.38)

### 15. stringer 2 edge 2: Shape (3D)

- Position: 780, 775, -120
- Rectangle Path 1 > Size: 52, 130
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 16. stringer 2 edge 1: Shape (3D)

- Position: 780, 840, -234.5
- Rectangle Path 1 > Size: 52, 229
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #4d5461 (0.3, 0.33, 0.38)

### 17. stringer 2 right face: Shape (3D)

- Position: 806, 710, 0
- Y Rotation: -90
- Path 1 > Path: path(8 points)
- Fill 1 > Color: #303640 (0.19, 0.21, 0.25)

### 18. stringer 2 left face: Shape (3D)

- Position: 754, 710, 0
- Y Rotation: -90
- Path 1 > Path: path(8 points)
- Fill 1 > Color: #303640 (0.19, 0.21, 0.25)

### 19. stringer 1 edge 8: Shape (3D)

- Rectangle Path 1 > Size: 52, 85
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)
- Position: 300, 882.5, -349

### 20. stringer 1 edge 7: Shape (3D)

- Position: 300, 795, 0
- Rectangle Path 1 > Size: 52, 744.852
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 21. stringer 1 edge 6: Shape (3D)

- Position: 300, 622.5, 349
- Rectangle Path 1 > Size: 52, 85
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 22. stringer 1 edge 5: Shape (3D)

- Position: 300, 580, 234.5
- Rectangle Path 1 > Size: 52, 229
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #4d5461 (0.3, 0.33, 0.38)

### 23. stringer 1 edge 4: Shape (3D)

- Position: 300, 645, 120
- Rectangle Path 1 > Size: 52, 130
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 24. stringer 1 edge 3: Shape (3D)

- Position: 300, 710, 0
- Rectangle Path 1 > Size: 52, 240
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #4d5461 (0.3, 0.33, 0.38)

### 25. stringer 1 edge 2: Shape (3D)

- Position: 300, 775, -120
- Rectangle Path 1 > Size: 52, 130
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #262b36 (0.15, 0.17, 0.21)

### 26. stringer 1 edge 1: Shape (3D)

- Position: 300, 840, -234.5
- Rectangle Path 1 > Size: 52, 229
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #4d5461 (0.3, 0.33, 0.38)

### 27. stringer 1 right face: Shape (3D)

- Position: 326, 710, 0
- Y Rotation: -90
- Path 1 > Path: path(8 points)
- Fill 1 > Color: #303640 (0.19, 0.21, 0.25)

### 28. stringer 1 left face: Shape (3D)

- Position: 274, 710, 0
- Y Rotation: -90
- Path 1 > Path: path(8 points)
- Fill 1 > Color: #303640 (0.19, 0.21, 0.25)

### 29. soft floor shadow: Shape (3D)

- Position: 540, 927, -15
- Opacity: 27
- Ellipse Path 1 > Size: 620, 800
- Fill 1 > Color: #33425c (0.2, 0.26, 0.36)

**Gaussian Blur**

- Blurriness: 74
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 30. pale: Solid

- Position: 540, 675, 0

**4-Color Gradient**

- Point 1: 150, 150
- Color 1: #edf5ff (0.93, 0.96, 1)
- Point 2: 950, 150
- Color 2: #d1e6ff (0.82, 0.9, 1)

## Glass Ribbons

1080×1350, 6 s at 30 fps.

### 1. Controls: Solid

- Position: 540, 675, 0
- Opacity: 0

**Ribbon sway (%)**

- Slider: 100

### 2. Liquid Glass: Adjustment layer (glass)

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

### 3. ribbon b: Shape

- Position: animated: 0s → 0, 0, 0, 6s → -30, 25, 0 expr
- Opacity: 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)
- Stroke 1 > Stroke Width: 90
- Stroke 1 > Line Cap: 2

### 4. ribbon a: Shape

- Stroke 1 > Stroke Width: 120
- Stroke 1 > Line Cap: 2
- Position: animated: 0s → 0, 0, 0, 6s → 30, -20, 0 expr
- Opacity: 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #ffffff (1, 1, 1)

### 5. glow: Shape

- Position: 0, 0, 0
- Path 1 > Path: path(3 points)
- Stroke 1 > Color: #59b34d (0.35, 0.7, 0.3)
- Stroke 1 > Stroke Width: 220
- Stroke 1 > Line Cap: 2

**Gaussian Blur**

- Blurriness: 120
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 6. mint: Solid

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

### 1. Controls: Solid

- Position: 540, 540, 0
- Opacity: 0

**Reveal progress (%)**

- Slider: animated: 0s → 0, 2.2s → 100

**Settle amount (px)**

- Slider: 96

**Stripe speed (%)**

- Slider: 100

**Dispersion**

- Slider: 16

### 2. Liquid Glass mark: Adjustment layer (glass)

- Opacity: 0 (expression)

**Liquid Glass**

- Shape from layer = mark
- Backdrop layer = Launch Mark — Stripe Backdrop
- Frost: 18
- Lens: 110
- Edge width: 90
- Shine: 0.6
- Dispersion: 16 (expression)
- Brightness: 0.02
- Vividness: 1.1
- Emboss: 0
- Sheen: 0.3
- Edge glare: 0.65
- Glare focus: 0.6
- Glare size: 20
- Fresnel: 0.6
- Dome: 1
- Iridescence: 0.15
- Iridescence size: 20

### 3. mark: Text

- Position: 540, 856, 0 (expression)
- Opacity: 0
- Text: font InterTight-Black, size 600, tracking 0, text S

### 4. Launch Mark — Stripe Backdrop: Precomp (hidden)

- Position: 540, 540, 0

### 5. Liquid Glass disc: Adjustment layer (glass)

- Opacity: 0 (expression)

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

### 6. disc: Shape

- Position: 540, 540, 0
- Scale: 2, 2, 100 (expression)
- Opacity: 0
- Ellipse Path 1 > Size: 860, 860
- Fill 1 > Color: #ffffff (1, 1, 1)

### 7. studio: Solid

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

## Launch Mark — Stripe Backdrop

1080×1080, 6 s at 30 fps.

### 1. Controls: Solid

- Position: 540, 540, 0
- Opacity: 0

**Stripe travel (px)**

- Slider: 700

### 2. soft prismatic stripes: Shape

- Group 13 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 13 > Contents > Rectangle Path 1 > Position: 900, 0
- Group 13 > Contents > Rectangle Path 1 > Roundness: 0
- Group 13 > Contents > Fill 1 > Color: #fcfcff (0.99, 0.99, 1)
- Group 14 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 14 > Contents > Rectangle Path 1 > Position: 1080, 0
- Group 14 > Contents > Rectangle Path 1 > Roundness: 0
- Group 14 > Contents > Fill 1 > Color: #c2e0fc (0.76, 0.88, 0.99)
- Group 15 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 15 > Contents > Rectangle Path 1 > Position: 1260, 0
- Group 15 > Contents > Rectangle Path 1 > Roundness: 0
- Group 15 > Contents > Fill 1 > Color: #e0cffa (0.88, 0.81, 0.98)
- Group 7 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 7 > Contents > Rectangle Path 1 > Position: -180, 0
- Group 7 > Contents > Rectangle Path 1 > Roundness: 0
- Group 7 > Contents > Fill 1 > Color: #e0cffa (0.88, 0.81, 0.98)
- Group 8 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 8 > Contents > Rectangle Path 1 > Roundness: 0
- Group 8 > Contents > Fill 1 > Color: #fcd9c7 (0.99, 0.85, 0.78)
- Group 9 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 9 > Contents > Rectangle Path 1 > Position: 180, 0
- Group 9 > Contents > Rectangle Path 1 > Roundness: 0
- Group 9 > Contents > Fill 1 > Color: #fcfcff (0.99, 0.99, 1)
- Group 10 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 10 > Contents > Rectangle Path 1 > Position: 360, 0
- Group 10 > Contents > Rectangle Path 1 > Roundness: 0
- Group 10 > Contents > Fill 1 > Color: #c2e0fc (0.76, 0.88, 0.99)
- Group 11 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 11 > Contents > Rectangle Path 1 > Position: 540, 0
- Group 11 > Contents > Rectangle Path 1 > Roundness: 0
- Group 11 > Contents > Fill 1 > Color: #e0cffa (0.88, 0.81, 0.98)
- Group 12 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 12 > Contents > Rectangle Path 1 > Position: 720, 0
- Group 12 > Contents > Rectangle Path 1 > Roundness: 0
- Group 12 > Contents > Fill 1 > Color: #fcd9c7 (0.99, 0.85, 0.78)
- Position: 190, 540, 0 (expression)
- Rotation: -30
- Rectangle Path 1 > Size: 180, 2400
- Rectangle Path 1 > Position: -1260, 0
- Rectangle Path 1 > Roundness: 0
- Fill 1 > Color: #fcfcff (0.99, 0.99, 1)
- Group 2 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 2 > Contents > Rectangle Path 1 > Position: -1080, 0
- Group 2 > Contents > Rectangle Path 1 > Roundness: 0
- Group 2 > Contents > Fill 1 > Color: #c2e0fc (0.76, 0.88, 0.99)
- Group 3 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 3 > Contents > Rectangle Path 1 > Position: -900, 0
- Group 3 > Contents > Rectangle Path 1 > Roundness: 0
- Group 3 > Contents > Fill 1 > Color: #e0cffa (0.88, 0.81, 0.98)
- Group 4 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 4 > Contents > Rectangle Path 1 > Position: -720, 0
- Group 4 > Contents > Rectangle Path 1 > Roundness: 0
- Group 4 > Contents > Fill 1 > Color: #fcd9c7 (0.99, 0.85, 0.78)
- Group 5 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 5 > Contents > Rectangle Path 1 > Position: -540, 0
- Group 5 > Contents > Rectangle Path 1 > Roundness: 0
- Group 5 > Contents > Fill 1 > Color: #fcfcff (0.99, 0.99, 1)
- Group 6 > Contents > Rectangle Path 1 > Size: 180, 2400
- Group 6 > Contents > Rectangle Path 1 > Position: -360, 0
- Group 6 > Contents > Rectangle Path 1 > Roundness: 0
- Group 6 > Contents > Fill 1 > Color: #c2e0fc (0.76, 0.88, 0.99)

**Gaussian Blur**

- Blurriness: 55
- Blur Dimensions: 1
- Repeat Edge Pixels: 1

### 3. light grey stripe base: Solid

- Position: 540, 540, 0

