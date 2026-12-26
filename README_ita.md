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
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <b>Italiano</b> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Schermo tattile locale di esercizio

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**A che punto è:** versione 0.0.9. Al banco, il firmware scritto su uno schermo ESP32-P4 da 7 pollici si avvia e mostra le sue pagine. Non vi è collegato alcun trasmettitore o nodo, quindi nessun valore sullo schermo proviene da apparati radio; il resto è provato con test su PC e un simulatore di schermo.

| | |
|---|---|
| Test | 26 (`ctest`, `unittest`) |

## Panoramica

NEXUSWAVE è una piattaforma modulare di nodi, sottosistemi e strumenti per generare, elaborare, distribuire, sorvegliare e controllare la radiodiffusione FM analogica. Lavora con MPX in banda base; non genera né amplifica RF.

Un piccolo schermo tattile accanto all'apparato per vedere lo stato e usarlo. Non è un controllore critico. Ha un primo firmware per una scheda ESP32-P4 da 7 pollici: pagine dello stato della catena audio, audio, MPX, RDS, trasmettitore, allarmi e cronologia, e sistema; impostazioni (otto lingue, temi, Wi-Fi e cavo, server); e aggiornamenti firmati da GitHub o da un pacchetto inviato allo schermo, entrambi disattivati per impostazione predefinita. Le azioni dell'operatore (accedere, riconoscere un allarme, identificare o riavviare un nodo, avviare o fermare una trasmissione, ciascuna con due tocchi) restano disattivate finché non si attivano; senza di esse lo schermo legge soltanto. È provato con test su PC, un simulatore di schermo e la compilazione; non è stato provato contro un trasmettitore reale. Lo schermo può anche modificare i testi in diretta dell'RDS di un nodo e l'orario di potenza di un trasmettitore; ogni editor ha il proprio interruttore, acceso alla consegna, e richiede le azioni dell'operatore (spente alla consegna) e un account di amministratore o tecnico. L'orario è una simulazione, come in NEXUSWAVE-SERVER, e nulla raggiunge un nodo; provato su PC con il simulatore di schermo e test, non sulla scheda.

## Schermate

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="Stato della catena audio. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Stato della catena audio. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="L'ultimo minuto del livello audio, sotto i nodi nella pagina Stato. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>L'ultimo minuto del livello audio, sotto i nodi nella pagina Stato. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="Audio di ogni nodo. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Audio di ogni nodo. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="Pagina MPX. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Pagina MPX. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="RDS di ogni nodo. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>RDS di ogni nodo. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="Modifica dei testi RDS in diretta dallo schermo, con dati inventati." width="60%">
</p>

<p align="center"><em>Modifica dei testi RDS in diretta dallo schermo, con dati inventati.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="Un avviso di emergenza sullo schermo, con i suoi interruttori. Dati inventati; nessun ricevitore è stato provato." width="60%">
</p>

<p align="center"><em>Un avviso di emergenza sullo schermo, con i suoi interruttori. Dati inventati; nessun ricevitore è stato provato.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="Comandi al trasmettitore, con le azioni dell'operatore attivate. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Comandi al trasmettitore, con le azioni dell'operatore attivate. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="Il secondo tocco che chiede di accendere la RF. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Il secondo tocco che chiede di accendere la RF. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="Allarmi e cronologia. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Allarmi e cronologia. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="Accesso dell'operatore. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Accesso dell'operatore. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="Dati dello schermo e del server. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Dati dello schermo e del server. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="Tema e luminosità. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Tema e luminosità. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="Rete via cavo e Wi-Fi. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Rete via cavo e Wi-Fi. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="Impostazioni del server. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Impostazioni del server. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="Aggiornamenti, con un pacchetto ricevuto in attesa di installazione. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Aggiornamenti, con un pacchetto ricevuto in attesa di installazione. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="Informazioni. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Informazioni. Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="Stato nel tema scuro «Deep blue» (lo schermo parte in bianco, argento e blu). Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda." width="60%">
</p>

<p align="center"><em>Stato nel tema scuro «Deep blue» (lo schermo parte in bianco, argento e blu). Disegnata dal simulatore di schermo con dati inventati; non è una foto della scheda.</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="La pagina statica del pannello aperta in un browser. È una prima versione statica: non riceve dati e il firmware non la serve ancora." width="50%">
</p>

<p align="center"><em>La pagina statica del pannello aperta in un browser. È una prima versione statica: non riceve dati e il firmware non la serve ancora.</em></p>

## Stato del progetto

🟢 Fatto e verificato · 🟡 Funziona con limiti noti · 🟠 Parziale o non verificato · 🔴 Non fatto

| Area | Stato | Cosa significa |
|---|---|---|
| Software | 🟠 | Scritto in parte: esistono i primi pezzi; le altre funzioni previste non sono scritte. |
| Test | 🟠 | Test automatici su PC con dati inventati; nessun apparecchio reale. |
| Hardware | 🟠 | Visto al banco: il firmware si avvia sullo schermo e mostra le sue pagine. Nessun apparato radio è collegato. |
| Documentazione | 🟠 | Otto README e prime note; crescerà con il codice. |

## Ambito previsto

- Schermate di stato locali
- Azioni dell'operatore confermate
- Funziona anche senza la console

## Architettura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - Architettura" width="100%">
</p>

Parti principali: Screen model, Operator actions.

## Struttura del repository

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - Struttura del repository" width="100%">
</p>

## Per iniziare

Clona il repository ed esegui il controllo e i test (Python 3.11 o superiore; gli altri strumenti dipendono dal linguaggio del repository):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Regole di base

- Su hardware reale, al banco, si è visto solo ciò che indica lo stato qui sopra; tutto il resto proviene da documenti, test o simulatori.
- Le protezioni critiche sono fisiche o in un controllore indipendente; nessun ruolo o comando le esclude e ogni nodo resta autonomo.
- Al banco usa un carico fittizio o nessuno stadio RF e rispetta la legge del tuo paese.

## Repository collegati

**NEXUSWAVE** è formato da repository indipendenti. Ognuno ha la sua versione, i suoi test e il suo README; questa è l'intera famiglia:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentazione, marchio e generatore di README di NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratti, modelli e schemi condivisi di NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contratto HTTP, WebSocket e MQTT versionato di NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Librerie client dell'API di NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulatori, vettori di conformità e banchi di NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algoritmi DSP riutilizzabili e motori MPX e RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embedded comune dei nodi NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP in MPX stereo e RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nodo di generazione RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nodo di elaborazione audio e ridondanza delle sorgenti
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor e analizzatore di audio, MPX e RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetria, allarmi e controllo autorizzato dei trasmettitori
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Server API di NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Trasporto, rilevamento e comunicazione sicura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Servizio di telemetria e allarmi del server
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componenti web condivisi e regole di design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Console web di NEXUSWAVE
* **NEXUSWAVE-HMI-LOCAL** (questo repository) - Schermo tattile locale di esercizio
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Elettronica, meccanica e catena MPX analogica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilità di prova, diagnostica e manutenzione
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installa e aggiorna NEXUSWAVE su un computer
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Controllo remoto e supervisione su Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Gestione e monitoraggio remoti su iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Stato e allarmi su un orologio Wear OS

## 👤 Autore

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licenza

GPL-3.0-or-later. Vedi [LICENSE](LICENSE). Controlla le licenze del codice di terzi prima di riutilizzarlo.
