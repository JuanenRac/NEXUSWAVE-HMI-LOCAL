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
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <b>Deutsch</b> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Lokaler Touchscreen zur Bedienung

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Stand:** Version 0.0.9. Am Prüftisch startet die auf einen 7-Zoll-Bildschirm mit ESP32-P4 geschriebene Firmware und zeigt ihre Seiten. Weder Sender noch Knoten sind angeschlossen, daher stammt kein Wert auf dem Bildschirm von Funktechnik; alles Weitere ist mit Host-Tests und einem Bildschirmsimulator erprobt.

| | |
|---|---|
| Tests | 26 (`ctest`, `unittest`) |

## Überblick

NEXUSWAVE ist eine modulare Plattform aus Knoten, Teilsystemen und Werkzeugen, um analogen UKW-Rundfunk zu erzeugen, zu verarbeiten, zu verteilen, zu überwachen und zu steuern. Sie arbeitet mit MPX im Basisband; sie erzeugt und verstärkt kein HF-Signal.

Ein kleiner Touchscreen neben dem Gerät, um den Zustand zu sehen und es zu bedienen. Er ist keine kritische Steuerung. Es gibt eine erste Firmware für eine 7-Zoll-ESP32-P4-Platine: Seiten für den Zustand der Audiokette, Audio, MPX, RDS, Sender, Alarme mit Verlauf und System; Einstellungen (acht Sprachen, Themen, WLAN und Kabel, Server); sowie signierte Aktualisierungen von GitHub oder aus einem an den Bildschirm gesendeten Paket, beide standardmäßig aus. Bedieneraktionen (anmelden, einen Alarm quittieren, einen Knoten identifizieren oder neu starten, eine Sendung starten oder stoppen, jeweils mit zwei Berührungen) sind bis zum Einschalten aus; ohne sie liest der Bildschirm nur. Erprobt mit Tests am PC, einem Bildschirmsimulator und Kompilierung; er wurde noch nicht gegen einen echten Sender erprobt. Der Bildschirm kann außerdem die laufenden RDS-Texte eines Knotens und den Leistungszeitplan eines Senders ändern; jeder Editor hat einen eigenen Schalter, ab Werk ein, und braucht die Bedieneraktionen (ab Werk aus) und ein Administrator- oder Technikerkonto. Der Zeitplan ist eine Simulation wie in NEXUSWAVE-SERVER, und nichts erreicht einen Knoten; am PC mit dem Bildschirmsimulator und Tests erprobt, nicht auf der Platine.

## Bildschirmfotos

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="Status der Audiokette. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Status der Audiokette. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="Die letzte Minute des Audiopegels, unter den Knoten auf der Statusseite. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Die letzte Minute des Audiopegels, unter den Knoten auf der Statusseite. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="Audio jedes Knotens. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Audio jedes Knotens. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="MPX-Seite. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>MPX-Seite. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="RDS jedes Knotens. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>RDS jedes Knotens. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="Bearbeiten der Live-RDS-Texte am Bildschirm, mit erfundenen Daten." width="60%">
</p>

<p align="center"><em>Bearbeiten der Live-RDS-Texte am Bildschirm, mit erfundenen Daten.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="Eine Notfallwarnung auf dem Bildschirm mit ihren Schaltern. Erfundene Daten; kein Empfänger wurde getestet." width="60%">
</p>

<p align="center"><em>Eine Notfallwarnung auf dem Bildschirm mit ihren Schaltern. Erfundene Daten; kein Empfänger wurde getestet.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="Senderbefehle bei eingeschalteten Bedieneraktionen. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Senderbefehle bei eingeschalteten Bedieneraktionen. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="Die zweite Berührung, die HF einschalten lässt. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Die zweite Berührung, die HF einschalten lässt. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="Alarme und Verlauf. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Alarme und Verlauf. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="Anmeldung des Bedieners. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Anmeldung des Bedieners. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="Werte von Bildschirm und Server. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Werte von Bildschirm und Server. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="Design und Helligkeit. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Design und Helligkeit. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="Kabel- und WLAN-Netzwerk. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Kabel- und WLAN-Netzwerk. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="Servereinstellungen. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Servereinstellungen. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="Aktualisierungen mit einem empfangenen Paket vor der Installation. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Aktualisierungen mit einem empfangenen Paket vor der Installation. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="Info. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Info. Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="Status im dunklen Design „Deep blue“ (der Bildschirm startet in Weiß, Silber und Blau). Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine." width="60%">
</p>

<p align="center"><em>Status im dunklen Design „Deep blue“ (der Bildschirm startet in Weiß, Silber und Blau). Vom Bildschirmsimulator mit erfundenen Daten gezeichnet; kein Foto der Platine.</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="Die statische Panel-Seite in einem Browser. Sie ist ein Grundgerüst: Sie erhält keine Daten und die Firmware liefert sie noch nicht aus." width="50%">
</p>

<p align="center"><em>Die statische Panel-Seite in einem Browser. Sie ist ein Grundgerüst: Sie erhält keine Daten und die Firmware liefert sie noch nicht aus.</em></p>

## Projektstatus

🟢 Fertig und geprüft · 🟡 Funktioniert mit bekannten Grenzen · 🟠 Teilweise oder ungeprüft · 🔴 Nicht vorhanden

| Bereich | Stand | Bedeutung |
|---|---|---|
| Software | 🟠 | Teilweise geschrieben: die ersten Teile sind da; die übrigen geplanten Funktionen fehlen. |
| Tests | 🟠 | Automatische Tests am PC mit erfundenen Daten; keine echten Geräte. |
| Hardware | 🟠 | Am Prüftisch gesehen: Die Firmware startet auf dem Bildschirm und zeigt ihre Seiten. Keine Funktechnik angeschlossen. |
| Dokumentation | 🟠 | Acht README und erste Notizen; wächst mit dem Code. |

## Geplanter Umfang

- Lokale Statusanzeigen
- Bestätigte Bedienaktionen
- Funktioniert auch ohne Konsole

## Architektur

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - Architektur" width="100%">
</p>

Hauptbestandteile: Screen model, Operator actions.

## Aufbau des Repositorys

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - Aufbau des Repositorys" width="100%">
</p>

## Erste Schritte

Repository klonen, dann Prüfung und Tests ausführen (Python 3.11 oder neuer; die übrigen Werkzeuge hängen von der Sprache des Repositorys ab):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Grundregeln

- Auf echter Hardware wurde nur am Prüftisch gesehen, was der Stand oben nennt; alles andere stammt aus Dokumenten, Tests oder Simulatoren.
- Kritische Schutzfunktionen sind physisch oder in einer unabhängigen Steuerung; keine Rolle und kein Befehl setzt sie außer Kraft, und jeder Knoten bleibt eigenständig.
- Am Prüfstand mit Kunstlast oder ohne HF-Stufe arbeiten und die Gesetze des Landes einhalten.

## Verwandte Repositorys

**NEXUSWAVE** besteht aus unabhängigen Repositorys. Jedes hat seine eigene Version, eigene Tests und ein eigenes README; das ist die ganze Familie:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Dokumentation, Marke und README-Generator von NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Gemeinsame Verträge, Modelle und Schemata von NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Versionierter HTTP-, WebSocket- und MQTT-Vertrag von NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Client-Bibliotheken der NEXUSWAVE-API
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulatoren, Konformitätsvektoren und Prüfstände von NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Wiederverwendbare DSP-Algorithmen sowie MPX- und RDS-Engine
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Gemeinsame Embedded-Software der NEXUSWAVE-Knoten
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP-Audio zu Stereo-MPX und RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Knoten für die RDS-Erzeugung
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Knoten für Audioverarbeitung und Quellenredundanz
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor und Analysator für Audio, MPX und RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetrie, Alarme und autorisierte Steuerung von Sendern
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - API-Server von NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, Erkennung und sichere Kommunikation
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Telemetrie- und Alarmdienst des Servers
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Gemeinsame Web-Komponenten und Designregeln
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Webkonsole von NEXUSWAVE
* **NEXUSWAVE-HMI-LOCAL** (dieses Repository) - Lokaler Touchscreen zur Bedienung
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Elektronik, Mechanik und analoge MPX-Kette
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Werkzeuge für Test, Diagnose und Wartung
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installiert und aktualisiert NEXUSWAVE auf einem Rechner
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Fernbedienung und Überwachung auf Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Fernbedienung und Überwachung auf dem iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Zustand und Alarme auf einer Wear-OS-Uhr

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Lizenz

GPL-3.0-or-later. Siehe [LICENSE](LICENSE). Lizenzen von Drittcode vor der Wiederverwendung prüfen.
