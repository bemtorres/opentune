# OpenTune

![OpenTune Logo](opentune_icono.png)

**OpenTune** is an open-source, zero-latency pitch correction and auto-tune application built with [JUCE](https://juce.com/). It offers real-time granular synthesis pitch shifting, intelligent scale snapping, and a professional-grade dark UI inspired by leading industry standard vocal processing software. 

Developed with ❤️ by [bemtorres](https://github.com/bemtorres).

*Read this in other languages: [Español](README.es.md).*

---

## 🚀 Features

- **Real-Time Pitch Tracking:** High-performance zero-crossing pitch detection algorithm optimized with noise-gates to prevent glitches during silence.
- **Granular Pitch Shifting:** High quality, formant-friendly tuning using granular synthesis crossfading.
- **Scale Snapping:** Instantly snap vocals to Major, Minor, or pure Chromatic scales across all 12 musical keys.
- **Retune Speed & Humanize:** From robotic T-Pain/Travis Scott effects (0ms) to natural, subtle pitch correction.
- **Built-in DSP FX:** Integrated Echo (Delay) and algorithmic Reverb to spatialise vocals instantly.
- **Live Oscilloscope:** Real-time visual feedback of the processed waveform.
- **Dynamic Themes:** Three distinct color palettes built-in:
  - `Tech / Audio Digital` (Neon Blue/Cyan)
  - `Sobria / Tecnológica` (Monochrome/Minimal)
  - `Premium / Musical` (Dark Violet/Magenta)

## 📸 Interface

![OpenTune Splash](opentune.gif)

*Zero Latency Pitch Correction with animated visualizer and interactive UI elements.*

---

## 🛠 Compilation (Build via CMake)

OpenTune uses **CMake** and the **JUCE Framework 8**. JUCE is fetched automatically via CMake FetchContent, so you do not need to install it manually.

### Requirements:
- Windows (Visual Studio 2022 / MSBuild) or macOS (Xcode)
- CMake (version 3.20 or higher)

### Build Instructions (Windows)

1. Clone the repository:
   ```bash
   git clone https://github.com/bemtorres/opentune.git
   cd opentune
   ```
2. Configure the build directory:
   ```bash
   cmake -B build
   ```
3. Compile the Plugin / Standalone app:
   ```bash
   cmake --build build --config Release
   ```
4. Find the executable! You can run the included `Abrir_OpenTune.bat` shortcut.
   *(Or navigate directly to `build\VoiceAutotune_artefacts\Release\Standalone\OpenTune.exe`)*

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🤝 Contributing

Pull requests are welcome. For major changes, please open an issue first to discuss what you would like to change.

---
**OpenTune v1.0.0** | A modern take on open-source vocal processing.
