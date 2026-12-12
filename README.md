# 🗡️ SteelTemple MasterSword — Ocarina of Time PC

### *Pure-Rust Native Static Recompilation · Vulkan 1.4 Fast-Path · OoT 1.1.3 & 1.1.1*

<p align="center">
  <img src="assets/mastersword.png" alt="MasterSword Crest" width="220">
</p>

[![Latest Release](https://img.shields.io/github/v/release/STS78721/OOT-MASTERSWORD?label=Latest%20Release&color=brightgreen)](https://github.com/STS78721/OOT-MASTERSWORD/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%20x86--64-0078D6)](https://github.com/STS78721/OOT-MASTERSWORD/releases/latest)
[![Toolchain](https://img.shields.io/badge/Toolchain-Pure%20Rust%20(Zero%20Python)-DEA584)](https://github.com/STS78721/OOT-MASTERSWORD)
[![Renderer](https://img.shields.io/badge/Renderer-Vulkan%201.4%20%2F%201.3-AC162C)](https://github.com/STS78721/OOT-MASTERSWORD)
[![Upscalers](https://img.shields.io/badge/Upscalers-DLSS%204.5%20%7C%20FSR%204.1%20%7C%20XeSS%202.0-76B900)](https://github.com/STS78721/OOT-MASTERSWORD/releases/latest)
[![DualSense](https://img.shields.io/badge/Controller-PS5%20DualSense%20Native-blueviolet)](https://github.com/STS78721/OOT-MASTERSWORD)

> [!IMPORTANT]
> **No copyrighted game files are included.** You need your own legally obtained copy of *The Legend of Zelda: Ocarina of Time* (Switch 2 Edition `1.1.3` or `1.1.1`) dumped from your own console. No Nintendo binaries, ROMs, saves, or cryptographic keys are distributed with this repository.

---

## ✨ What's New in MasterSword `v0.3.0`

- **Pure-Rust Engine & Zero-Python End-User Pipeline:** Single self-contained `MasterSwordLauncher.exe` (Slint GUI, `.nup` reader, RomFS indexer, ARM64→LLVM IR lifter, site-table patcher, bundled `llvm-mingw` + `ffmpeg` + `SDL3` + Vulkan 1.4 headers) — zero Python runtime required on player PCs.
- **Full OoT `1.1.3` & `1.1.1` Support:** `96/96` audited high-FPS, graphics, AVX2 cloth, occlusion, Zstd, and memory hook sites across both versions, reading your `.nup` container in place without extracting 24 GB to disk.
- **Vulkan 1.3 Baseline + Automatic Vulkan 1.4 Fast-Path:** Dynamically negotiates `VK_API_VERSION_1_4` on supported drivers (`maintenance5`, `maintenance6`, `pushDescriptor`, `indexTypeUint8`, `vertexAttributeInstanceRateDivisor`, plus opt-in `RX_VK_HOST_IMAGE_COPY=1`) with automatic Vulkan 1.3 fallback (`RX_VK_NO_14=1`).
- **Major CPU & GPU Performance Architecture:**
  - Native Rust Horizon OS sync primitives (`hos-sync`), native Rust AVX2 audio DSP (`hos-audio-dsp`), native AVX2 cloth solver (`cloth`), native AVX2 occlusion rasterizer (`occ-raster`), and native `libzstd` streaming decode.
  - PtrHash indirect dispatch, hot/cold function splitting, native MXCSR FP flush-to-zero, 256-page write-mark summaries, Skip Upscaler Wait, `LOAD_OP_CLEAR` folding, lean draw recording, and multi-threaded shader & pipeline precompilation (`38,809` programs / `39,232+` graphics pipelines).
- **Upscaling & Locked Multi-Frame Generation (`2×–6×`):**
  - NVIDIA DLSS 4.5 + DLSS-G Multi-Frame Generation (Streamline 2.14.16) with **3×+ MFG Reflex paced-off fix** eliminating render-thread `vkLatencySleepNV` stalls for locked `180 FPS` (`Base 60 × 3`) frame pacing.
  - AMD FSR 4.1.2 / 3.1, Intel XeSS 2.0.2, native 4K output, and full HDR10 support.
- **AAA MasterSword Obsidian Identity & 7 Built-In Menu Themes:**
  - Custom **MasterSword Obsidian & Triforce Gold** default UI + 6 additional built-in themes under **Interface → Menu theme**: *OOT MasterSword (Kokiri)*, *OOT Options (Amber)*, *Crimson Dark*, *Switch Light*, *Classic*, and *Modern blue*.
  - Native MSVC `/MT /GUARD:CF` **MasterSword Setup Wizard** (`MasterSword-0.3.0-Full-Setup-Wizard.exe`) with clean in-place upgrades that preserve your saves, `settings.toml`, `MasterSword.exe`, and mods, plus standalone direct double-click launch on `MasterSword.exe`.

---

## 🚀 Quick Start (Windows x86-64)

1. Download **`MasterSword-0.3.0-Full-Setup-Wizard.exe`** (or **`MasterSword-0.3.0-Portable-StandAlone.zip`**) from the [Latest Release](https://github.com/STS78721/OOT-MASTERSWORD/releases/latest).
2. Run the Setup Wizard to install `MasterSwordLauncher.exe` (upgrades cleanly over existing installs without touching your saves or settings).
3. Open **MasterSwordLauncher**, select your own *Ocarina of Time* `1.1.3` or `1.1.1` `.nup` file (or unpacked dump folder), and click **Build**.
4. Launch directly from **MasterSwordLauncher** or double-click **`MasterSword.exe`** anytime.

---

## 🛠️ Architecture Overview

| Layer | Implementation |
|---|---|
| **Launcher & Build Pipeline** | Pure Rust (`MasterSwordLauncher.exe` + Slint GUI + bundled `llvm-mingw`, `SDL3`, `ffmpeg`, Vulkan 1.4 headers) |
| **AOT Lifter & Optimizer** | Pure Rust ARM64 → LLVM IR lifter with PtrHash lookup, hot/cold splitting, and PGO support |
| **Native Rust Runtime Kernels** | `hos-sync`, `hos-audio-dsp` (AVX2), `cloth` (AVX2), `occ-raster` (AVX2), `game-core`, `game-ui`, `effect-compiler`, `mod-store` |
| **Graphics Backend** | Native Vulkan 1.4 / 1.3 NVN 2 renderer (`mastersword_vk.dll`), mesh shaders, RT acceleration structures + opacity micromaps, ReShade FX, DLSS 4.5 / DLSS-G / FSR 4.1 / XeSS 2.0 |
| **Windows Installer** | Native MSVC `/MT /GUARD:CF` SDL3 + Dear ImGui + zstd self-extractor (`tools/installers/mastersword/installer.cpp`) |

---

## ⚖️ License

This project is licensed under **GPL-3.0-or-later**. See [LICENSE](LICENSE) for details.
