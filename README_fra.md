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
  <b>Français</b> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Écran tactile local d'exploitation

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Où en est le projet :** version 0.0.9. Au banc, le micrologiciel écrit sur un écran ESP32-P4 de 7 pouces démarre et affiche ses pages. Aucun émetteur ni nœud n'y est relié, donc aucune valeur à l'écran ne provient d'un équipement radio ; le reste est éprouvé par des tests sur PC et un simulateur d'écran.

| | |
|---|---|
| Tests | 26 (`ctest`, `unittest`) |

## Vue d'ensemble

NEXUSWAVE est une plateforme modulaire de nœuds, de sous-systèmes et d'outils pour générer, traiter, distribuer, surveiller et contrôler la radiodiffusion FM analogique. Elle travaille en MPX bande de base ; elle ne génère ni n'amplifie de RF.

Un petit écran tactile près de l'équipement pour voir l'état et l'exploiter. Ce n'est pas un contrôleur critique. Il a un premier micrologiciel pour une carte ESP32-P4 de 7 pouces : pages d'état de la chaîne audio, audio, MPX, RDS, émetteur, alarmes et historique, et système ; réglages (huit langues, thèmes, Wi-Fi et câble, serveur) ; et mises à jour signées depuis GitHub ou depuis un paquet envoyé à l'écran, les deux désactivées par défaut. Les actions de l'opérateur (se connecter, acquitter une alarme, identifier ou redémarrer un nœud, démarrer ou arrêter une émission, chacune en deux touchers) sont désactivées tant qu'on ne les active pas ; sans elles, l'écran ne fait que lire. Il est essayé avec des tests sur PC, un simulateur d'écran et la compilation ; il n'a pas été essayé contre un émetteur réel. L'écran peut aussi modifier les textes en direct du RDS d'un nœud et l'horaire de puissance d'un émetteur ; chaque éditeur a son propre interrupteur, activé à la livraison, et exige les actions de l'opérateur (désactivées à la livraison) et un compte administrateur ou technicien. L'horaire est une simulation, comme dans NEXUSWAVE-SERVER, et rien n'atteint un nœud ; essayé sur PC avec le simulateur d'écran et des tests, pas sur la carte.

## Captures d'écran

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="État de la chaîne audio. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>État de la chaîne audio. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="La dernière minute du niveau audio, sous les nœuds de la page État. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>La dernière minute du niveau audio, sous les nœuds de la page État. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="Audio de chaque nœud. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Audio de chaque nœud. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="Page MPX. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Page MPX. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="RDS de chaque nœud. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>RDS de chaque nœud. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="Modification des textes RDS en direct depuis l'écran, avec des données inventées." width="60%">
</p>

<p align="center"><em>Modification des textes RDS en direct depuis l'écran, avec des données inventées.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="Une alerte d'urgence à l'écran, avec ses interrupteurs. Données inventées ; aucun récepteur n'a été essayé." width="60%">
</p>

<p align="center"><em>Une alerte d'urgence à l'écran, avec ses interrupteurs. Données inventées ; aucun récepteur n'a été essayé.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="Ordres à l'émetteur, actions de l'opérateur activées. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Ordres à l'émetteur, actions de l'opérateur activées. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="Le second toucher qui demande la mise en marche de la RF. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Le second toucher qui demande la mise en marche de la RF. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="Alarmes et historique. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Alarmes et historique. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="Connexion de l'opérateur. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Connexion de l'opérateur. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="Données de l'écran et du serveur. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Données de l'écran et du serveur. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="Thème et luminosité. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Thème et luminosité. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="Réseau filaire et Wi-Fi. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Réseau filaire et Wi-Fi. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="Réglages du serveur. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Réglages du serveur. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="Mises à jour, avec un paquet reçu en attente d'installation. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>Mises à jour, avec un paquet reçu en attente d'installation. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="À propos. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>À propos. Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="État dans le thème sombre « Deep blue » (l'écran démarre en blanc, argent et bleu). Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte." width="60%">
</p>

<p align="center"><em>État dans le thème sombre « Deep blue » (l'écran démarre en blanc, argent et bleu). Dessinée par le simulateur d'écran avec des données inventées ; ce n'est pas une photo de la carte.</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="La page statique du panneau ouverte dans un navigateur. C'est une première version statique : aucune donnée ne lui parvient et le micrologiciel ne la sert pas encore." width="50%">
</p>

<p align="center"><em>La page statique du panneau ouverte dans un navigateur. C'est une première version statique : aucune donnée ne lui parvient et le micrologiciel ne la sert pas encore.</em></p>

## État du projet

🟢 Fait et vérifié · 🟡 Fonctionne avec des limites connues · 🟠 Partiel ou non vérifié · 🔴 Pas fait

| Domaine | État | Signification |
|---|---|---|
| Logiciel | 🟠 | Écrit en partie : les premières pièces existent ; les autres fonctions prévues ne sont pas écrites. |
| Tests | 🟠 | Tests automatiques sur PC avec des données inventées ; aucun matériel réel. |
| Matériel | 🟠 | Vu au banc : le micrologiciel démarre sur l'écran et affiche ses pages. Aucun équipement radio n'est relié. |
| Documentation | 🟠 | Huit README et premières notes ; elle grandira avec le code. |

## Périmètre prévu

- Écrans d'état locaux
- Actions de l'opérateur confirmées
- Fonctionne sans la console

## Architecture

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - Architecture" width="100%">
</p>

Parties principales: Screen model, Operator actions.

## Structure du dépôt

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - Structure du dépôt" width="100%">
</p>

## Démarrage

Clonez le dépôt puis lancez le contrôle et les tests (Python 3.11 ou plus récent ; les autres outils dépendent du langage du dépôt) :

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Règles de base

- Seul ce que l'état ci-dessus indique a été vu sur du matériel réel, au banc ; le reste provient de documents, de tests ou de simulateurs.
- Les protections critiques sont physiques ou dans un contrôleur indépendant ; aucun rôle ni commande ne les annule, et chaque nœud reste autonome.
- Au banc, utilisez une charge fictive ou aucun étage RF et respectez la loi de votre pays.

## Dépôts liés

**NEXUSWAVE** est composé de dépôts indépendants. Chacun a sa version, ses tests et son README ; voici toute la famille :

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentation, marque et générateur de README de NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contrats, modèles et schémas partagés de NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrat HTTP, WebSocket et MQTT versionné de NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Bibliothèques clientes de l'API NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulateurs, vecteurs de conformité et bancs de NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algorithmes DSP réutilisables et moteurs MPX et RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Logiciel embarqué commun des nœuds NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP vers MPX stéréo et RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nœud de génération RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nœud de traitement audio et de redondance des sources
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Moniteur et analyseur audio, MPX et RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Télémétrie, alarmes et contrôle autorisé d'émetteurs
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Serveur d'API de NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, découverte et communication sécurisée
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Service de télémétrie et d'alarmes du serveur
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Composants web partagés et règles de design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Console web de NEXUSWAVE
* **NEXUSWAVE-HMI-LOCAL** (ce dépôt) - Écran tactile local d'exploitation
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Électronique, mécanique et chaîne MPX analogique
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilitaires de test, de diagnostic et de maintenance
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installe et met à jour NEXUSWAVE sur un ordinateur
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Exploitation et supervision à distance sur Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Exploitation et supervision à distance sur iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - État et alarmes sur une montre Wear OS

## 👤 Auteur

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licence

GPL-3.0-or-later. Voir [LICENSE](LICENSE). Vérifiez les licences du code tiers avant de le réutiliser.
