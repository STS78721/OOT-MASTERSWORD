<div align="center">

<img src="assets/mastersword.png" width="160" alt="MasterSword Crest">

# 🗡️ MasterSword

### *The Legend of Zelda: Ocarina of Time*, running natively on Windows PC

*A Pure-Rust static recompilation with an automatic Vulkan 1.4 fast-path — not an emulator.*

[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%7C%2011-0078D6?style=for-the-badge&logo=windows&logoColor=white)](#-quick-start)
[![Toolchain](https://img.shields.io/badge/Toolchain-Pure%20Rust%20%28Zero%20Python%29-DEA584?style=for-the-badge&logo=rust&logoColor=black)](#-under-the-hood)
[![Vulkan](https://img.shields.io/badge/Vulkan-1.4%20Fast--Path%20%2F%201.3-AC162C?style=for-the-badge&logo=vulkan&logoColor=white)](#-highlights)
[![Game](https://img.shields.io/badge/OoT-1.1.3%20%7C%201.1.1-D4AF37?style=for-the-badge)](#-status)
[![Release](https://img.shields.io/badge/Release-0.3.0-52D18C?style=for-the-badge)](https://github.com/STS78721/OOT-MASTERSWORD/releases/tag/0.3.0)
[![Upscalers](https://img.shields.io/badge/DLSS%204.5%20%7C%20FSR%204.1%20%7C%20XeSS%202.0-2%C3%97--6%C3%97%20FG-76B900?style=for-the-badge&logo=nvidia&logoColor=white)](#-highlights)
[![License](https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge)](#-license)

**[Quick Start](#-quick-start)** · **[Highlights](#-highlights)** · **[Setup Wizard](#-aaa-setup-wizard)** · **[7 Menu Themes](#-7-built-in-menu-themes)** · **[Status](#-status)** · **[Under the Hood](#-under-the-hood)**

</div>

---

> [!IMPORTANT]
> **No copyrighted game files are included.** You need your own legally dumped copy of *The Legend of Zelda: Ocarina of Time* (**`1.1.3`** or **`1.1.1`**): a `.nup` container or unpacked `exefs` + `romfs` dump folder. This repository contains only the recompiler, runtime, renderer, and native tools — no Nintendo binaries, ROMs, saves, or cryptographic keys.

> [!NOTE]
> **What's New in `0.3.0`:** Complete **Pure-Rust Zero-Python pipeline** (`MasterSwordLauncher.exe`), full **OoT `1.1.3` & `1.1.1` support** (`96/96` audited hook sites, reading your `.nup` in place), **automatic Vulkan 1.4 fast-path** (`maintenance5`, `maintenance6`, `pushDescriptor`, `indexTypeUint8`, clean Vulkan 1.3 fallback), **locked 3×–6× DLSS Frame Generation** (`180 FPS` with our 3×+ MFG Reflex paced-off fix), **7 built-in MasterSword menu themes**, and our native MSVC **MasterSword Obsidian & Triforce Gold Setup Wizard**.

---

## 🖥️ AAA Setup Wizard

<p align="center">
  <img src="assets/showcase/setup_welcome.png" width="49%" alt="MasterSword Setup Wizard — Welcome">
  <img src="assets/showcase/setup_folder.png" width="49%" alt="MasterSword Setup Wizard — Install Folder">
</p>

<div align="center">
  <em>Native MSVC <code>/MT /GUARD:CF</code> Setup Wizard — MasterSword Obsidian &amp; Triforce Gold UI, clean in-place upgrades that preserve your saves, settings, and mods, zero admin rights required.</em>
</div>

---

## ✨ Highlights

<table>
<tr>
<td width="50%" valign="top">

### ⚡ Pure-Rust Engine & Native AVX2 Kernels
Every ARM64 instruction of the game is lifted **ahead of time** into native x86-64 machine code — zero CPU emulation at runtime.
- **Zero-Python End-User Pipeline:** Single self-contained `MasterSwordLauncher.exe` (Slint GUI, `.nup` reader, RomFS indexer, ARM64 lifter, site patcher, bundled `llvm-mingw`, `SDL3`, `ffmpeg`, and Vulkan 1.4 headers).
- **Native Rust Runtime:** `hos-sync` Horizon OS synchronization, AVX2 `hos-audio-dsp`, AVX2 `cloth` simulation, AVX2 `occ-raster` occlusion rasterizer, PtrHash indirect dispatch, hot/cold code splitting, native MXCSR FP, and native `libzstd` streaming decode.
- **Reads `.nup` In Place:** Builds directly from your `1.1.3` or `1.1.1` `.nup` without unpacking 24 GB of RomFS files to disk.

### 🔥 Automatic Vulkan 1.4 Fast-Path (`1.3` Fallback)
- Dynamically negotiates **`VK_API_VERSION_1_4`** on supported drivers with core **`maintenance5`**, **`maintenance6`**, **`pushDescriptor`**, **`indexTypeUint8`**, and **`vertexAttributeInstanceRateDivisor`** (plus opt-in `RX_VK_HOST_IMAGE_COPY=1`), falling back seamlessly to **Vulkan 1.3** on older GPUs (`RX_VK_NO_14=1`).
- Native **Mesh Shaders**, hardware **Ray-Tracing acceleration structures + Opacity Micromaps**, `LOAD_OP_CLEAR` folding, lean draw recording, 256-page write-mark summaries, and Skip Upscaler Wait.
- **Zero Shader Stutter:** Multi-threaded precompilation builds all **38,809** shader programs & **39,232+** pipelines into a persistent cache (`0.0 ms` shader wait in play).

</td>
<td width="50%" valign="top">

### 🎯 Locked 180 FPS (`2×–6×` MFG) & Modern Upscalers
- **NVIDIA DLSS 4.5 & DLSS-G Multi-Frame Generation (`2×–6×`):** Full Streamline 2.14.16 integration with our **3×+ MFG Reflex paced-off fix**, eliminating render-thread `vkLatencySleepNV` stalls for rock-solid **locked `180 FPS`** (`Base 60 × 3`, `3.7 ms` GPU time).
- **AMD FSR 4.1.2 / 3.1 & Intel XeSS 2.0.2:** Full multi-vendor upscaling + DLAA + native 4K (`3840×2160`) output and **HDR10**.
- **25 Built-In ReShade Presets** + live in-game FPS / frame-time telemetry overlay.

### 🎨 Live In-Game Menu & 7 MasterSword Themes
Press **Insert / F1** anytime (or your controller menu chord) to open the live GPU-rendered menu with instant graphics, upscaling, frame generation, audio, controls, mods, and theme switching — no restart needed for most settings.

### 🎮 Native PC Controls & DualSense Immersion
- First-class **PS5 DualSense** (native haptics, controller speaker via RenHDrum, gyroscope, PS5 prompts), **Xbox**, **Switch Pro**, and **Keyboard & Mouse** with fully rebindable keys, native mouse camera, and 16 localized UI languages.
- **Direct Double-Click Launch:** Launch via `MasterSwordLauncher.exe` or double-click `MasterSword.exe` directly — auto-saves settings to `config/settings.toml` and logs to `logs/mastersword_log.txt`.

</td>
</tr>
</table>

---

## 🎨 7 Built-In Menu Themes

Switch themes live under **Interface → Menu theme** (all 7 ship built-in — zero extra downloads):

| Theme | Style & Palette |
|---|---|
| **MasterSword Obsidian** *(Default)* | Deep Hyrule midnight obsidian `#0e131f`, luminous Triforce gold `#f0c44b`, sacred sky `#8ec5fc`, Kokiri emerald `#52d18c` |
| **OOT MasterSword (Kokiri)** | Deep Kokiri forest greens `#0f1b15`, Master Sword hilt blue `#40a4f0`, Triforce gold `#eec644`, warm parchment ink |
| **OOT Options (Amber)** | Classic OoT Options warm mahogany leather `#422a27`, terracotta copper `#ca8052`, vibrant amber-gold `#ee9a1c` |
| **Crimson Dark** | Pitch-dark obsidian `#141419` with razor-sharp crimson accents `#e8303c` and crisp white typography |
| **Switch Light** | Clean bright system-settings white/grey `#f2f3f7` with crisp cyan-blue `#0088b8` highlights |
| **Classic** | Warm Hyrule parchment tan and antique gold with classic compact corners |
| **Modern blue** | Sleek slate-navy panels with soft sapphire blue focus accents |

---

## 📊 Status

| Area | Status | Notes |
|---|:---:|---|
| **OoT `1.1.3` (`b2881798`) & `1.1.1` (`e0f3ccfa`)** | ✅ Working | `96/96` core performance, graphics, cloth, occlusion & Zstd sites verified |
| **Boot, Title, Saves & Full Gameplay** | ✅ Working | Direct double-click launch, all save slots preserved across upgrades |
| **Vulkan 1.4 Fast-Path + 1.3 Auto-Fallback** | ✅ Working | `maintenance5/6`, `pushDescriptor`, `indexTypeUint8`, `0` failed uploads |
| **DLSS 4.5 + DLSS-G `2×–6×` + Reflex MFG Fix** | ✅ Working | Locked `60 / 180 FPS` verified on RTX 5070 Ti (`3.7 ms` GPU, `0.0 ms` wait) |
| **AMD FSR 4.1.2 / 3.1 & Intel XeSS 2.0.2** | ✅ Working | Auto GPU detection + HDR10 + native 4K `3840×2160` output |
| **Native Rust Sync, AVX2 Audio DSP & AVX2 Cloth** | ✅ Working | Full multi-threaded host execution with zero Python runtime |
| **DualSense (Haptics, Speaker, Gyro), Xbox & KBM** | ✅ Working | Native SDL3 controller support + 16 localized languages |
| **7 Built-In Themes & Native MSVC Setup Wizard** | ✅ Working | Clean-room Zero-Fault Shipping Gate verified (`System32`-only `PATH`) |

---

## 🚀 Quick Start

### Option A — Windows Setup Wizard *(Recommended)*
1. Download **`MasterSword-0.3.0-Full-Setup-Wizard.exe`** from the [**Latest Release**](https://github.com/STS78721/OOT-MASTERSWORD/releases/latest).
2. Run the wizard to install **`MasterSwordLauncher.exe`** (installing over an existing folder upgrades cleanly while keeping your saves, `settings.toml`, `MasterSword.exe`, upscalers, and mods).
3. Open **MasterSwordLauncher**, select your own *Ocarina of Time* **`1.1.3`** or **`1.1.1`** `.nup` file (or unpacked dump folder), and click **Build**.
4. Press **Play** — or double-click **`MasterSword.exe`** / your Desktop shortcut anytime.

### Option B — Portable Archive
1. Download **`MasterSword-0.3.0-Portable-StandAlone.zip`** (or **`MasterSword-0.3.0-Update.zip`** for existing installs) and extract anywhere.
2. Run **`MasterSwordLauncher.exe`**, point it to your `.nup` or dump folder, and build **`MasterSword.exe`**.

### Useful Runtime Environment Knobs
| Variable | Effect |
|---|---|
| `RX_VK_NO_14=1` | Force Vulkan 1.3 baseline instead of automatic Vulkan 1.4 fast-path |
| `RX_VK_HOST_IMAGE_COPY=1` | Opt-in to Vulkan 1.4 `vkCopyMemoryToImage` for aligned BC textures (non-Streamline) |
| `RX_VK_REFLEX_MFG_SLEEP=1` | Re-enable active render-thread `vkLatencySleepNV` during 3×+ MFG |
| `HOS_SANDBOX=1` | Enforce AppContainer confinement when launching via `MasterSwordLauncher.exe` |

---

## 🔧 Under the Hood

```mermaid
flowchart LR
    NUP["Your OoT 1.1.3 / 1.1.1 .nup or Dump"] --> LAUNCHER["MasterSwordLauncher.exe\n(Pure Rust · Zero Python)"]
    LAUNCHER --> LIFTER["AOT ARM64 → LLVM IR Lifter\n+ 96 Audited Hook Sites"]
    LIFTER --> EXE["MasterSword.exe\n(Native x86-64 + Rust AVX2 Kernels)"]
    LAUNCHER --> VK["mastersword_vk.dll\n(Vulkan 1.4 Fast-Path / 1.3 Fallback)"]
    EXE --> VK
    VK --> GPU["DLSS 4.5 / 2x-6x MFG · FSR 4.1 · XeSS 2.0 · HDR10"]
```

| Layer | Technology |
|---|---|
| **Launcher & Toolchain** | Pure Rust (`MasterSwordLauncher.exe` + Slint UI + bundled `llvm-mingw`, `SDL3`, `ffmpeg`, Vulkan 1.4 headers) |
| **AOT Recompiler** | Rust ARM64 → LLVM IR lifter, PtrHash indirect dispatch, hot/cold splitting, PGO profile support |
| **Native Rust Kernels** | `hos-sync`, `hos-audio-dsp` (AVX2), `cloth` (AVX2), `occ-raster` (AVX2), `game-core`, `game-ui`, `effect-compiler`, `mod-store` |
| **Vulkan Renderer** | `mastersword_vk.dll` — Vulkan 1.4 / 1.3 NVN 2 backend, mesh shaders, RT AS + opacity micromaps, ReShade FX, DLSS / DLSS-G / FSR 4 / XeSS |
| **Windows Installer** | Native MSVC `/MT /GUARD:CF` SDL3 + Dear ImGui + zstd self-extractor (`tools/installers/mastersword/installer.cpp`) |

---

## 🙏 Credits & licence

Part of the SteelTemple recomp family alongside **[SkywardTears](https://github.com/STS78721/SkywardTears)**, **[WildWinds](https://github.com/STS78721/WildWinds)**, **[MKW-THWOMP](https://github.com/STS78721/MKW-THWOMP)**, **[YATMB](https://github.com/STS78721/YATMB)**, **[MTF-ShadowRacket](https://github.com/STS78721/MTF-ShadowRacket)**, **[SlowSeparation](https://github.com/STS78721/SlowSeparation)**, **[dkb-BANANAS](https://github.com/STS78721/dkb-BANANAS)**, **[ORBIT](https://github.com/STS78721/ORBIT)**, **[SUNHOUND](https://github.com/STS78721/SUNHOUND)**, **[SMBWONDERBLOOM](https://github.com/STS78721/SMBWONDERBLOOM)**, **[BYEGUIDE](https://github.com/STS78721/BYEGUIDE)**, **[SteelTempleSanctum](https://github.com/STS78721/SteelTempleSanctum)**, and **[totk-pc-recomp-SteelTempleBuild](https://github.com/STS78721/totk-pc-recomp-SteelTempleBuild)**. Built on **SteelTemple-RS**, **Slint**, **LLVM**, **SDL3**, **Vulkan Memory Allocator (VMA)**, **NVIDIA Streamline SDK**, **AMD FidelityFX SDK**, **Intel XeSS SDK**, **FFmpeg (LGPL)**, **libopus**, and **zstd**.

Licensed under the **GNU GPL v3 or later** (see [`LICENSE`](LICENSE)); permissive and third-party notices are preserved in the repository.
