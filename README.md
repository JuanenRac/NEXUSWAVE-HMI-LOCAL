<!-- =============================================================================
NEXUSWAVE-HMI-LOCAL
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-HMI-LOCAL banner" width="100%">
</p>

# NEXUSWAVE-HMI-LOCAL

<p align="center">
  <b>English</b> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Local touch screen of operation

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Where it stands:** version 0.0.9. On a bench, the firmware written to a 7-inch ESP32-P4 screen starts and shows its pages. No transmitter or node is connected to it, so no value on the screen comes from radio equipment; the rest is tried with host tests and a screen simulator.

| | |
|---|---|
| Tests | 26 (`ctest`, `unittest`) |

## Overview

NEXUSWAVE is a modular platform of nodes, subsystems and tools to generate, process, distribute, monitor and control analog FM broadcast. It works with MPX baseband; it does not generate or amplify RF.

A small touch screen next to the equipment to see the state and operate it. It is not a critical controller. It has a first firmware for a 7-inch ESP32-P4 board: pages for the audio chain status, audio, MPX, RDS, transmitter, alarms and history, and system; settings (eight languages, themes, Wi-Fi and cable, server); and signed updates from GitHub or from a package sent to the screen, both off by default. Operator actions (sign in, acknowledge an alarm, identify or restart a node, start or stop a transmission, each with two touches) are off until switched on; without them the screen only reads. It is tried with host tests, a screen simulator and compilation; it has not been tried against a real transmitter. The screen can also change the live texts of the RDS of a node and the power timetable of a transmitter; each editor has its own switch, on as delivered, and needs the operator actions (off as delivered) and an administrator or technician account. The timetable is a simulation, as in NEXUSWAVE-SERVER, and nothing reaches a node; tried on a PC with the screen simulator and tests, not on the board.

## Screenshots

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="Status of the audio chain. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Status of the audio chain. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="The last minute of the audio level, below the nodes on the Status page. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>The last minute of the audio level, below the nodes on the Status page. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="Audio of each node. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Audio of each node. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="MPX page. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>MPX page. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="RDS of each node. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>RDS of each node. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="Editing the live RDS texts from the screen, with made-up data." width="60%">
</p>

<p align="center"><em>Editing the live RDS texts from the screen, with made-up data.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="An emergency warning on the screen, with its switches. Made-up data; no receiver has been tried." width="60%">
</p>

<p align="center"><em>An emergency warning on the screen, with its switches. Made-up data; no receiver has been tried.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="Transmitter orders, with operator actions switched on. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Transmitter orders, with operator actions switched on. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="The second touch that asks for RF on. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>The second touch that asks for RF on. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="Alarms and history. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Alarms and history. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="Operator sign-in. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Operator sign-in. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="Screen and server figures. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Screen and server figures. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="Theme and brightness. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Theme and brightness. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="Cable and Wi-Fi network. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Cable and Wi-Fi network. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="Server settings. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Server settings. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="Updates, waiting to install a received package. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Updates, waiting to install a received package. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="About. Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>About. Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="Status in the dark theme "Deep blue" (the screen starts in the white, silver and blue one). Drawn by the screen simulator with made-up data; not a photograph of the board." width="60%">
</p>

<p align="center"><em>Status in the dark theme "Deep blue" (the screen starts in the white, silver and blue one). Drawn by the screen simulator with made-up data; not a photograph of the board.</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="The static panel page opened in a browser. It is a first static version: no data reaches it and the firmware does not serve it yet." width="50%">
</p>

<p align="center"><em>The static panel page opened in a browser. It is a first static version: no data reaches it and the firmware does not serve it yet.</em></p>

## Project status

🟢 Done and verified · 🟡 Works, with known limits · 🟠 Partly done or not verified yet · 🔴 Not done

| Area | State | What it means here |
|---|---|---|
| Software | 🟠 | Partly written: the first pieces exist; the rest of the planned features are not written. |
| Tests | 🟠 | Automated tests on a PC with made-up data; no real equipment. |
| Hardware | 🟠 | Seen on a bench: the firmware starts on the screen and shows its pages. No radio equipment is connected. |
| Documentation | 🟠 | Eight READMEs and first notes; it will grow with the code. |

## Planned scope

- Local status screens
- Confirmed operator actions
- Keeps working without the console

## Architecture

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - Architecture" width="100%">
</p>

Main parts: Screen model, Operator actions.

## Repository structure

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - Repository structure" width="100%">
</p>

## Getting started

Clone the repository and run the check and the tests (Python 3.11 or newer; the other tools depend on the language of the repository):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Ground rules

- Only what the state above names has been seen on real hardware, on a bench; everything else comes from documents, tests or simulators.
- Critical protections are physical or in an independent controller; no role or command overrides them, and every node keeps local autonomy.
- Use a dummy load or no RF stage on the bench and follow the law of your country.

## Related repositories

**NEXUSWAVE** is made of independent repositories. Each one has its own version, its own tests and its own README; this is the whole family:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentation, brand and README generator of NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Shared contracts, models and schemas of NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Versioned HTTP, WebSocket and MQTT contract of NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Client libraries of the NEXUSWAVE API
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulators, conformance vectors and benches of NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Reusable DSP algorithms and the MPX and RDS engines
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Common embedded software of the NEXUSWAVE nodes
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP audio to stereo MPX and RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - RDS generation node
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Audio processing and source redundancy node
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Audio, MPX and RDS monitor and analyser
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Transmitter telemetry, alarms and authorised control
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - API server of NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, discovery and secure communication
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Telemetry and alarm service of the server
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Shared web components and design rules
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Web console of NEXUSWAVE
* **NEXUSWAVE-HMI-LOCAL** (this repository) - Local touch screen of operation
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Electronics, mechanics and analog MPX chain
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Test, diagnosis and maintenance utilities
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installs and updates NEXUSWAVE on a computer
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Remote operation and monitoring on Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Remote operation and monitoring on iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - State and alarms on a Wear OS watch

## 👤 Author

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Check the licences of third-party code before reusing it.
