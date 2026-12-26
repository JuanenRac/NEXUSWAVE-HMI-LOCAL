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
  <b>Español</b> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Pantalla táctil local de operación

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Dónde está:** versión 0.0.9. En banco, el firmware grabado en una pantalla ESP32-P4 de 7 pulgadas arranca y muestra sus páginas. No tiene conectado ningún transmisor ni nodo, así que ningún valor de la pantalla viene de un equipo de radio; lo demás está probado con pruebas en PC y un simulador de pantalla.

| | |
|---|---|
| Pruebas | 26 (`ctest`, `unittest`) |

## Resumen

NEXUSWAVE es una plataforma modular de nodos, subsistemas y herramientas para generar, procesar, distribuir, supervisar y controlar radiodifusión FM analógica. Trabaja con MPX en banda base; no genera ni amplifica RF.

Una pequeña pantalla táctil junto al equipo para ver el estado y operarlo. No es un controlador crítico. Tiene un primer firmware para una placa ESP32-P4 de 7 pulgadas: páginas del estado de la cadena de audio, audio, MPX, RDS, transmisor, alarmas e historial, y sistema; ajustes (ocho idiomas, temas, Wi-Fi y cable, servidor); y actualizaciones firmadas desde GitHub o desde un paquete enviado a la pantalla, las dos apagadas por defecto. Las acciones del operador (iniciar sesión, reconocer una alarma, identificar o reiniciar un nodo, arrancar o parar una emisión, cada una con dos toques) están apagadas hasta activarlas; sin ellas la pantalla solo lee. Se prueba con pruebas en PC, un simulador de pantalla y compilación; no se ha probado contra un transmisor real. La pantalla puede además cambiar los textos en directo del RDS de un nodo y el horario de potencia de un transmisor; cada editor tiene su propio interruptor, encendido de fábrica, y necesita las acciones del operador (apagadas de fábrica) y una cuenta de administrador o técnico. El horario es una simulación, como en NEXUSWAVE-SERVER, y nada llega a un nodo; probado en un PC con el simulador de pantalla y pruebas, no en la placa.

## Capturas de pantalla

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="Estado de la cadena de audio. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Estado de la cadena de audio. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="El último minuto del nivel de audio, debajo de los nodos en la página Estado. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>El último minuto del nivel de audio, debajo de los nodos en la página Estado. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="Audio de cada nodo. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Audio de cada nodo. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="Página MPX. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Página MPX. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="RDS de cada nodo. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>RDS de cada nodo. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="Edición de los textos RDS en directo desde la pantalla, con datos inventados." width="60%">
</p>

<p align="center"><em>Edición de los textos RDS en directo desde la pantalla, con datos inventados.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="Un aviso de emergencia en la pantalla, con sus interruptores. Datos inventados; no se ha probado con ningún receptor." width="60%">
</p>

<p align="center"><em>Un aviso de emergencia en la pantalla, con sus interruptores. Datos inventados; no se ha probado con ningún receptor.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="Órdenes al transmisor, con las acciones del operador activadas. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Órdenes al transmisor, con las acciones del operador activadas. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="El segundo toque que pide encender la RF. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>El segundo toque que pide encender la RF. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="Alarmas e historial. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Alarmas e historial. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="Sesión del operador. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Sesión del operador. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="Datos de la pantalla y del servidor. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Datos de la pantalla y del servidor. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="Tema y brillo. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Tema y brillo. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="Red por cable y Wi-Fi. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Red por cable y Wi-Fi. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="Ajustes del servidor. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Ajustes del servidor. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="Actualizaciones, con un paquete recibido a la espera de instalarse. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Actualizaciones, con un paquete recibido a la espera de instalarse. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="Acerca de. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Acerca de. Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="Estado con el tema oscuro «Deep blue» (la pantalla empieza en el blanco, plata y azul). Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa." width="60%">
</p>

<p align="center"><em>Estado con el tema oscuro «Deep blue» (la pantalla empieza en el blanco, plata y azul). Dibujada por el simulador de pantalla con datos inventados; no es una foto de la placa.</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="La página estática del panel abierta en un navegador. Es una primera versión estática: no le llegan datos y el firmware todavía no la sirve." width="50%">
</p>

<p align="center"><em>La página estática del panel abierta en un navegador. Es una primera versión estática: no le llegan datos y el firmware todavía no la sirve.</em></p>

## Estado del proyecto

🟢 Hecho y verificado · 🟡 Funciona, con límites conocidos · 🟠 Hecho en parte o sin verificar · 🔴 Sin hacer

| Área | Estado | Qué significa aquí |
|---|---|---|
| Software | 🟠 | Escrito en parte: existen las primeras piezas; el resto de las funciones previstas no está escrito. |
| Pruebas | 🟠 | Pruebas automáticas en un PC con datos inventados; sin equipos reales. |
| Hardware | 🟠 | Visto en banco: el firmware arranca en la pantalla y muestra sus páginas. No hay equipo de radio conectado. |
| Documentación | 🟠 | Ocho README y primeras notas; crecerá con el código. |

## Alcance previsto

- Pantallas locales de estado
- Acciones del operador confirmadas
- Sigue funcionando sin la consola

## Arquitectura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - Arquitectura" width="100%">
</p>

Partes principales: Screen model, Operator actions.

## Estructura del repositorio

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - Estructura del repositorio" width="100%">
</p>

## Primeros pasos

Clona el repositorio y ejecuta la comprobación y las pruebas (Python 3.11 o superior; el resto de herramientas depende del lenguaje del repositorio):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Reglas básicas

- En hardware real, en banco, solo se ha visto lo que dice el estado de arriba; lo demás viene de documentos, pruebas o simuladores.
- Las protecciones críticas son físicas o de un controlador independiente; ningún rol ni comando las anula y cada nodo conserva autonomía local.
- En el banco, usa carga ficticia o ninguna etapa de RF y cumple la ley de tu país.

## Repositorios relacionados

**NEXUSWAVE** está formado por repositorios independientes. Cada uno tiene su versión, sus pruebas y su README; esta es la familia completa:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentación, marca y generador de README de NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratos, modelos y esquemas compartidos de NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrato HTTP, WebSocket y MQTT versionado de NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Librerías cliente del API de NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simuladores, vectores de conformidad y bancos de NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algoritmos DSP reutilizables y motores MPX y RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embebido común de los nodos NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP a MPX estéreo y RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nodo de generación RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nodo de procesado de audio y redundancia de fuentes
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor y analizador de audio, MPX y RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetría, alarmas y control autorizado de transmisores
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Servidor del API de NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transporte, descubrimiento y comunicación segura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Servicio de telemetría y alarmas del servidor
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componentes web compartidos y reglas de diseño
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Consola web de NEXUSWAVE
* **NEXUSWAVE-HMI-LOCAL** (este repositorio) - Pantalla táctil local de operación
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Electrónica, mecánica y cadena MPX analógica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilidades de prueba, diagnóstico y mantenimiento
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Instala y actualiza NEXUSWAVE en un ordenador
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Operación remota y supervisión en Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Operación remota y supervisión en iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Estado y alarmas en un reloj Wear OS

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licencia

GPL-3.0-or-later. Ver [LICENSE](LICENSE). Revisa las licencias del código de terceros antes de reutilizarlo.
