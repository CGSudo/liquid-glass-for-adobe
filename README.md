<div align="center">
  <img src=".ai/brand/logo-mark.svg" width="104" height="104" alt="Merge mark">
  <h1>Liquid Glass for Adobe</h1>
  <p>Live, refracting glass for Photoshop, Illustrator and After Effects.</p>
</div>

[![GitHub release downloads](https://img.shields.io/github/downloads/CGSudo/liquid-glass-for-adobe/total?label=release%20downloads&color=0057ff&labelColor=101216)](https://github.com/CGSudo/liquid-glass-for-adobe/releases/latest)
[![GitHub stars](https://img.shields.io/github/stars/CGSudo/liquid-glass-for-adobe?style=flat&color=6ca8ff&labelColor=101216)](https://github.com/CGSudo/liquid-glass-for-adobe/stargazers)
[![MIT licence](https://img.shields.io/badge/licence-MIT-0057ff?labelColor=101216)](LICENSE)

<!-- promo -->
[![Liquid Glass for Adobe: launch film (click for the full video with sound)](promo/out/liquid-glass-promo.webp)](https://github.com/CGSudo/liquid-glass-for-adobe/releases/latest/download/LiquidGlass-for-Adobe-0.9.0-launch.mp4)

**[Download](https://github.com/CGSudo/liquid-glass-for-adobe/releases/latest)** · [Website](https://cgsudo.github.io/liquid-glass-for-adobe/) · [Settings guide](docs/guide/settings.md) · [AI handoff](docs/llms-full.txt)

## Platform status

| App or platform | Status |
| --- | --- |
| Photoshop | ✓ Windows tested |
| Illustrator | ✓ Windows |
| After Effects | ✓ Windows |
| macOS | In progress for the next phase. Untested and may have bugs. |
| Premiere Pro | Planned |

## What's new in 0.9.0

- **Liquid merge** comes to Photoshop and Illustrator, joining After Effects. Per-shape overrides let members keep their own optics within one glass body.
- **After Effects layer picker** adds members with **+ Add layer** and gives each member an **Override**.
- **About 10× faster Liquid Merge rendering** in [1080p engine benchmarks](docs/research/2026-12-15-render-speed.md), plus redesigned panels, crash logs, and a new Merge mark and installer.

## Install on Windows

1. Open the [latest release](https://github.com/CGSudo/liquid-glass-for-adobe/releases/latest) and download the file ending in `Setup.exe`.
2. Close your Adobe apps, run the installer, and click **Install**.
3. Reopen your app. Use **Plugins › Liquid Glass for Adobe › Make Glass** in Photoshop, **Effect › Stylize › Liquid Glass** in Illustrator, or **Effects › CGSudo › Liquid Glass** in After Effects.

## Why this exists

I built Liquid Glass after a Photoshop job meant rebuilding the same glass effect every time the design moved. My creative director told me to “focus on creating your designs, not on figuring out how to build an effect.” So I made the tool I wished we had. [Read the story](https://cgsudo.github.io/liquid-glass-for-adobe/#story).

**Made by CG Sudo** · [LinkedIn](https://www.linkedin.com/in/cgsudo/) · [GitHub](https://github.com/CGSudo)

<details>
<summary>Build from source</summary>

Install Node.js and Rust, then run `npm install`, `rustup target add wasm32-unknown-unknown`, and `npm test`.

- **Photoshop.** Run `cargo build -p glass_core --release --target wasm32-unknown-unknown`. Copy `target/wasm32-unknown-unknown/release/glass_core.wasm` to `photoshop/`. Run `powershell -ExecutionPolicy Bypass -File install.ps1 -NoInstall` to package the `.ccx`.
- **Native hosts.** See [Illustrator build steps](illustrator/README.md#build-and-install) and [After Effects build steps](aftereffects/README.md#build-and-install) for SDK and Visual Studio requirements.
- **Release packages.** Run `powershell -ExecutionPolicy Bypass -File release.ps1` to build the downloads in `dist/release`.

</details>

<details>
<summary>Logs and crash reports</summary>

### Logs and crash reports

- **Illustrator and After Effects.** `%APPDATA%\Sudo Liquid Glass` holds `ai.log`, `ae.log`, rotated logs and `crashes\crash-*`. Set `LG_LOG_LEVEL=debug` before launching the app for extra detail.
- **Photoshop.** UXP PluginData holds `ps.log`, `ps.1.log`, `steps.txt` and `crashes/err-*.txt`. On Windows, open `%APPDATA%\Adobe\UXP\PluginsStorage\PHSP\<version>\External\com.liquidglass.photoshop\PluginData\`. For developer installs, use `Developer` in place of `External`.
- **Collect diagnostics on Windows.** Run the command below and review the report before attaching it to an issue. Include the host version and reproduction steps. Share minidumps privately.

```powershell
powershell -ExecutionPolicy Bypass -File tools/crash_report.ps1 -Out "$env:TEMP\liquid-glass-report.md"
```

</details>

<details>
<summary>FAQ</summary>

- **Is it free?** Yes. The project uses the [MIT licence](LICENSE).
- **Will edits flatten my document?** Your source layers stay editable and the live glass reads the artwork underneath.
- **Does it work on Mac?** macOS is the next phase. It remains untested and may have bugs.
- **Which settings should I use?** Start with the [recipes](docs/guide/settings.md#recipes) or browse the [website FAQ](https://cgsudo.github.io/liquid-glass-for-adobe/#faq).

</details>
