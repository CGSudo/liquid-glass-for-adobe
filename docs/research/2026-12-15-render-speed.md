# Liquid Glass render speed

## 1080p engine measurements

Windows, Intel Core i7-10700F, 16 logical processors, Rust 1.99.1 release build. The benchmark renders 1920×1080 RGBA8 over a synthetic backdrop with gradients, fine lines, a checkerboard and hard edges. It measures warm median wall time over repeated frames, with raster masks generated outside the timer. Baseline is `f584011` with timing probes. After Effects supplies the backdrop, rasterizes the masks and composites the result in its own render path, so these timings cover the engine.

[LiquidGlass-Keynote.jsx](../../aftereffects/templates/LiquidGlass-Keynote.jsx) uses four separate rounded tiles and a tab bar. The benchmark applies its tile settings (26 px edge, lens 90, frost 6 px, shine 1, dispersion 30, default 24 px merge) to synthetic groups of two, four and six circles. [LiquidGlass-Showcase.jsx](../../aftereffects/templates/LiquidGlass-Showcase.jsx) supplies the three-drop Liquid Merge keyframe positions and the Bubble Pair base and dome override settings. Those fixtures rasterize the circles at rest at the selected positions. AE's motion warp, coverage weighting and final composition are outside the timer.

| Fixture | Baseline ms | Bounded union ms | + Exact sweeps ms | Final ms | Speedup | Max / mean / active mean (8-bit levels) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Keynote 2 circles | 222.58 | 123.86 | 72.40 | 18.75 | 11.9× | 1 / 0.000002 / 0.000060 |
| Keynote 4 circles | 440.51 | 116.42 | 80.54 | 30.42 | 14.5× | 1 / 0.000003 / 0.000053 |
| Keynote 6 circles | 557.32 | 144.00 | 127.34 | 41.70 | 13.4× | 1 / 0.000005 / 0.000054 |
| Liquid Merge, meet | 312.82 | 121.20 | 87.84 | 27.71 | 11.3× | 1 / 0.000002 / 0.000034 |
| Liquid Merge, split | 284.15 | 148.85 | 93.55 | 36.46 | 7.8× | 1 / 0.000003 / 0.000048 |
| Bubble Pair, base pass | 220.83 | 133.93 | 98.94 | 45.15 | 4.9× | 1 / 0.000006 / 0.000048 |
| Bubble Pair, override pass | 227.17 | 144.42 | 110.08 | 49.86 | 4.6× | 1 / 0.000006 / 0.000048 |

The two intermediate builds matched the baseline byte for byte across all seven frames. They used seven warm repeats. The baseline and final columns are a nine-repeat rerun with finer stage probes. The final build includes slot-specific padding and skips absent sites in the distance envelope. All alpha bytes match the baseline.

Liquid Merge is close to the 33.3 ms engine budget for 30 fps on this machine. The six-circle frosted frame and the two-pass Bubble Pair still exceed it. Bubble Pair costs about 95 ms for the two engine passes alone, down from 448 ms, before AE's override weighting and host work. Live AE playback still needs an in-app measurement.

Max and mean differences use 8-bit straight RGBA. The active mean includes pixels with nonzero alpha in either frame. Comparing active pixels as well as the whole frame prevents a large transparent area from hiding a difference.

### Stage wall time

These stage means come from separate timed runs and can differ from the warm frame medians. Surface build maps the exact distance to height, surface blur smooths the height, and shading includes compositing into the engine's RGBA result. Every frost value here uses the original blur at full pixel resolution.

| Fixture | SDF / union ms | Fused distance ms | Surface build ms | Surface blur ms | Frost blur ms | Shade ms |
| --- | --- | --- | --- | --- | --- | --- |
| Keynote 2 | 151.12 → 8.33 | 33.91 → 1.22 | 4.09 → 1.90 | 10.32 → 0.82 | 26.41 → 1.70 | 7.76 → 2.03 |
| Keynote 4 | 336.97 → 13.07 | 39.88 → 2.78 | 5.88 → 3.29 | 12.89 → 1.69 | 30.36 → 3.41 | 9.57 → 3.31 |
| Keynote 6 | 457.46 → 20.38 | 33.61 → 3.36 | 7.18 → 5.26 | 11.09 → 1.78 | 25.74 → 3.47 | 10.08 → 4.05 |
| Liquid Merge, meet | 214.92 → 17.99 | 31.22 → 2.03 | 4.89 → 3.20 | 9.79 → 0.89 | off | 8.84 → 3.24 |
| Liquid Merge, split | 212.40 → 20.62 | 31.10 → 6.92 | 5.47 → 4.62 | 9.77 → 2.93 | off | 7.69 → 4.25 |
| Bubble Pair, base | 143.43 → 20.11 | 31.58 → 5.46 | 8.80 → 7.72 | 9.97 → 1.85 | off | 12.45 → 7.18 |
| Bubble Pair, override | 149.17 → 19.49 | 32.94 → 5.15 | 10.13 → 8.78 | 10.40 → 3.31 | off | 14.00 → 9.11 |

The original union scanned the entire 2.07 MP frame twice per mask for inside and outside distances. Union accounted for roughly two-thirds to four-fifths of baseline engine time. On the four-circle fixture, unpacking the backdrop fell from 8.91 to 1.46 ms, and inactive shadow and halo preparation fell from 5.39 ms to below 0.01 ms. Staging and copying its cropped output took 1.32 ms.

### Shader CPU time

These approximate CPU-ms are extrapolated from one in 32 covered pixels across shading threads. Timer overhead and scheduling make the small measurements noisy. The dispersion column measures the red and blue lookups, including the bilinear color samples those channels require at zero dispersion. Green is the center lookup along the bent ray. Compositing includes the engine's alpha math and RGBA8 packing.

| Fixture | Refraction math | Green lookup | Red / blue lookups | Glare | Compositing |
| --- | --- | --- | --- | --- | --- |
| Keynote 2 | 1.28 → 0.95 | 3.41 → 2.86 | 2.81 → 2.18 | off | 0.96 → 1.06 |
| Keynote 4 | 1.68 → 2.77 | 8.91 → 5.23 | 3.96 → 4.13 | off | 1.43 → 4.04 |
| Keynote 6 | 3.71 → 5.27 | 9.20 → 8.43 | 8.33 → 6.89 | off | 2.86 → 6.81 |
| Liquid Merge, meet | 1.40 → 1.79 | 4.63 → 5.88 | 3.37 → 5.47 | 0.31 → 0.69 | 1.26 → 1.83 |
| Liquid Merge, split | 2.01 → 2.64 | 5.48 → 8.26 | 4.41 → 6.91 | 2.14 → 2.56 | 1.64 → 2.93 |
| Bubble Pair, base | 2.84 → 4.67 | 10.13 → 15.58 | 8.13 → 13.81 | 0.52 → 3.26 | 2.72 → 5.32 |
| Bubble Pair, override | 4.18 → 5.52 | 11.70 → 14.67 | 10.57 → 15.38 | 11.68 → 14.02 | 10.09 → 5.25 |

## CPU changes

1. **Bound each signed distance field.** A smooth minimum can carry the influence of a distant field toward the edge by at most one merge width at each remaining step. A padded bounding box therefore preserves coverage at the same 8-bit thresholds. The fold retains layer order. Zero merge uses binary union directly.
2. **Sweep binary columns before solving the Euclidean distance transform.** Two row-contiguous sweeps find the closest feature above and below. The exact horizontal transform solves the resulting squared distances. Inside distances only need rows and columns containing the mask. This speeds up the per-slot fields and the final fused surface field.
3. **Limit full-resolution shading and filtering to the support of the glass.** With shadow and dim off, render a crop when it covers at most half the input area. Its padding covers both passes of height smoothing and, for frost, the maximum lens displacement, three box passes and bilinear reads. Clear samples read the original RGBA8 directly. Zero shadow and halo avoid allocating float planes, and grain uses the original frame coordinates.

## After Effects cost

The current adjustment-layer route takes the composite from input and uses the source layers as mask planes. [RenderFrameT](../../aftereffects/Source/GlassHost.h) already bounds the input to the shapes plus a render margin. Actual ROI size varies with separation, lens, motion and override parameters.

| Active liquid slots | Motion bounds requests | Current-frame pre-render requests | SmartRender pixel input calls | Core passes |
| ---: | ---: | ---: | ---: | --- |
| 2 (Bubble Pair) | 38 | 10 | 4 | 1 base + 1 override |
| 3 (Liquid Merge) | 53 | 10 | 5 | 1 base |
| 4 | 68 | 10 | 6 | 1 + enabled overrides |
| 6 | 98 | 10 | 8 | 1 + enabled overrides |

These are code counts assuming live bounds for active slots. SampleLiquid and SmartPreRender issue 16 bounds requests over one second for each active slot, including the newest sample, and one probe for each unused slot. The 10 current-time requests cover input, Shape from layer, backdrop, and Layer 2–8. SmartRender retrieves the input, main shape, optional backdrop and occupied extra slots, plus one output checkout. The motion samples request rectangles, and the host can reuse those dependencies internally. The four separately rendered Keynote icons can each issue 23 motion bounds requests and run one core pass. The tab bar adds its own core pass. [After Effects SDK glue](../../aftereffects/Source/LiquidGlassAE.cpp)

AE also scans alpha bounds, packs the source masks and backdrop, warps each active liquid mask and composites the result. [BlendOverrides](../../aftereffects/Source/GlassHost.h) re-renders the same group for every enabled override, then uses box-filtered coverage to weight each color delta. The Bubble Pair benchmark measures the two engine passes individually. The fallback direct-layer route can still render and check out its backdrop helper in both pre-render and SmartRender. The previous AE measurements include the cost of that legacy route. [December 14 investigation](2026-12-14-ae-performance-and-liquid.md)

## Why the iPhone can do it live

Apple confirms real-time lensing and says `GlassEffectContainer` renders glass effects together so they can morph and share rendering work. Apple's public documentation leaves the private shader, field representation and blur settings unspecified. The mapping below describes a practical GPU implementation of those behaviors. [Meet Liquid Glass](https://developer.apple.com/videos/play/wwdc2025/219/), [GlassEffectContainer](https://developer.apple.com/documentation/swiftui/glasseffectcontainer)

| GPU implementation for simple UI shapes | Our current raster pipeline |
| --- | --- |
| Evaluate analytic signed distances to circles and rounded rectangles in the fragment shader. Fold them with a smooth minimum and derive coverage and normals at the shaded point. This avoids a per-pixel distance transform for those primitives. | AE hands us alpha masks. The CPU transforms each raster mask for smooth union, then transforms the fused alpha and blurs its height field to get normals. Arbitrary text and footage need a raster-compatible path. |
| Build a filtered, downsampled backdrop mip and sample its appropriate level for frost. Use the sharp level for clear rims and fine detail. Apple provides a Metal Gaussian pyramid primitive that filters and downsamples mip levels. | The CPU blurs a full-resolution RGB region with three separable box passes, then bilinearly samples it. [Metal Gaussian pyramid](https://developer.apple.com/documentation/metalperformanceshaders/mpsimagegaussianpyramid) |
| Sample the backdrop at displaced RGB coordinates and apply sheen, glare and alpha in a GPU pass over visible glass. Keep the backdrop and intermediate surfaces on the device. | CPU row workers shade covered pixels. AE supplies the adjustment-layer composite, converts the ROI to RGBA8, then composites the returned straight-alpha bytes. [Metal render-pass sample](https://developer.apple.com/documentation/metal/customizing-render-pass-setup) |

## GPU port plan

1. **After Effects on Windows.** Prototype on the adjustment-layer route using the Adobe SDK's `SDK_Invert_ProcAmp` sample. The bundled sample negotiates `PF_Cmd_SMART_RENDER_GPU` with `PF_GPU_Framework_DIRECTX` and binds D3D12 resources. The SDK declares `PF_OutFlag2_SUPPORTS_GPU_RENDER_F32` and `PF_OutFlag2_SUPPORTS_DIRECTX_RENDERING`. Use the CPU SmartRender fallback when AE cannot provide a supported GPU path. Verify the target AE version and GPU mode on the test machine. [Adobe After Effects SDK](https://developer.adobe.com/after-effects/), [GPU SDK build guide](https://ae-plugins.docsforadobe.dev/intro/gpu-build-instructions/)
2. **Port in parity order.** Start with one backdrop and analytic circle or rounded-rectangle slots. Keep normal, RGB dispersion, glare and final compositing on the device. Match current coverage and straight-alpha output first with the same full-resolution blur. Test a downsampled frost mip against high-frequency footage and the mean 0.5/255 limit before enabling it. Keep the exact CPU route for arbitrary raster masks until a GPU field path meets parity. Reuse fused coverage for override looks and profile checkout costs independently.
3. **Photoshop.** Adobe documents Rust/Wasm in UXP and pixel buffers through the Imaging API. Its published UXP API provides no documented WebGPU contract. Keep Wasm as the portable path. Adobe also documents native C++ hybrid addons for Photoshop 24.2+. A native GPU prototype would need a separate platform build and measurements including the Imaging API transfer costs. [UXP Rust/Wasm samples](https://developer.adobe.com/photoshop/uxp/2022/guides/code-samples/), [Photoshop Imaging API](https://developer.adobe.com/photoshop/uxp/2022/ps-reference/media/imaging), [UXP platform](https://developer.adobe.com/uxp/), [UXP hybrid plugins](https://developer.adobe.com/uxp/guides/how-to/hybrid-plugins/)

## Reproduce

```powershell
cargo test -p glass_core --release perf::render_speed -- --ignored --nocapture
```

Optionally set `LG_PERF_RUNS` for repeats and `LG_PERF_BASELINE` to an absolute directory of reference frames. With `LG_PERF_RECORD=1` the test writes the reference frames from the selected build. Unset it when running the candidate to compare all seven frames and enforce the threshold.

`cargo test`, `npm test` via `npm.cmd` and `aftereffects/test/run_test.ps1` exited 0. The optional release benchmark passed its baseline comparison. The rebuilt Wasm passed the Photoshop engine and path tests from the build directory. The 62-float parameter layout is covered by the Rust and host checks.
