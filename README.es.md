# OpenTune

![OpenTune Logo](opentune_icono.png)

**OpenTune** es una aplicación de auto-tune y corrección de tono (*pitch correction*) de latencia cero, de código abierto y construida con [JUCE](https://juce.com/). Ofrece un motor granular matemático en tiempo real, soporte de escalas inteligentes, y una interfaz oscura de nivel profesional inspirada en los líderes de la industria del procesamiento vocal.

Desarrollado con ❤️ por [bemtorres](https://github.com/bemtorres).

*Leer esto en otros idiomas: [English](README.md).*

---

## 🚀 Características

- **Rastreo de Tono en Tiempo Real:** Algoritmo rápido de detección de cruzamiento por cero (Zero-Crossing) mejorado con "noise-gates" para evitar chasquidos (*glitches*) causados por ruido de fondo.
- **Pitch Shifting Granular:** Cambio de tono con formantes respetados utilizando fundidos cruzados de síntesis granular (*crossfading*).
- **Ajuste de Escala:** Ajusta la voz al instante usando escalas Mayores, Menores o puramente Cromáticas en los 12 tonos musicales posibles.
- **Velocidad de Afinado (Retune) & Humanización:** Desde efectos robóticos tipo T-Pain/Travis Scott (0 milisegundos) hasta correcciones sutiles y transparentes.
- **Opciones DSP Integradas:** Delay tipo eco y una Reverb espacial y gruesa para los vocales.
- **Osciloscopio en Vivo:** Respuesta visual del dibujo de la onda vocal en tiempo real (30 FPS).
- **Temas Dinámicos:** Tres opciones integradas que cambian los colores de la interfaz al vuelo:
  - `Tech / Audio Digital` (Eléctrico / Cyan y Azul Neón)
  - `Sobria / Tecnológica` (Monocromático, minimalismo Blanco/Negro)
  - `Premium / Musical` (Sofisticado Púrpura y Magenta)

## 📸 Interfaz

![OpenTune Splash](opentune.gif)

*Corrección con afinación ultra rápida, panel con retroalimentación visual al milisegundo e interactivo.*

---

## 🛠 Compilación a través de CMake

OpenTune usa las librerías nativas **C++ de JUCE Framework 8**. JUCE se descarga automáticamente durante la etapa de compilación gracias a CMake, por lo que no es necesario instalarlo aparte en la computadora.

### Requisitos Funcionales:
- Windows (Visual Studio 2022 o herramientas de MSBuild) o macOS (Xcode para soporte CoreAudio).
- Sistema de compilado (CMake 3.20 o superior).

### Instrucciones de Compilación (Ejemplo en Windows)

1. Clona el repositorio oficial de GitHub:
   ```bash
   git clone https://github.com/bemtorres/opentune.git
   cd opentune
   ```
2. Analiza el directorio y configura el área de construcción `build`:
   ```bash
   cmake -B build
   ```
3. Compila el software (Versiones Standalone completas o Plugins VST3/AU):
   ```bash
   cmake --build build --config Release
   ```
4. Busca tu ejecutable listo dentro del ecosistema creado. Se incluye el atajo a terminal `.bat`.
   *(O ve de manera directa al directorio central: `build\VoiceAutotune_artefacts\Release\Standalone\OpenTune.exe`)*

## 📄 Licencia

Este proyecto está bajo licencia **MIT** - consulta el archivo de [LICENSE](LICENSE) general para expandir sus directrices de uso libre y personal.

## 🤝 Colaboradores

Peticiones de *Pull Request* son bienvenidas. Para cambios o reportes de fallas (*Bugs*), abra una sección de Issues para dialogar con nosotros sobre sugerencias.

---
**OpenTune v1.0.0** | Llevando el procesamiento de voz a un futuro más accesible.
