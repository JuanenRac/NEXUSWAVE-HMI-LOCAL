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
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <b>Português</b>
</p>

### Ecrã tátil local de operação

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Em que ponto está:** versão 0.0.9. Em bancada, o firmware gravado num ecrã ESP32-P4 de 7 polegadas arranca e mostra as suas páginas. Não tem nenhum emissor nem nó ligado, por isso nenhum valor no ecrã vem de equipamento de rádio; o resto está testado com testes em PC e um simulador de ecrã.

| | |
|---|---|
| Testes | 26 (`ctest`, `unittest`) |

## Resumo

O NEXUSWAVE é uma plataforma modular de nós, subsistemas e ferramentas para gerar, processar, distribuir, supervisionar e controlar a radiodifusão FM analógica. Trabalha com MPX em banda base; não gera nem amplifica RF.

Um pequeno ecrã tátil junto do equipamento para ver o estado e operá-lo. Não é um controlador crítico. Tem um primeiro firmware para uma placa ESP32-P4 de 7 polegadas: páginas do estado da cadeia de áudio, áudio, MPX, RDS, emissor, alarmes e histórico, e sistema; definições (oito idiomas, temas, Wi-Fi e cabo, servidor); e atualizações assinadas do GitHub ou de um pacote enviado para o ecrã, ambas desligadas por predefinição. As ações do operador (iniciar sessão, confirmar um alarme, identificar ou reiniciar um nó, arrancar ou parar uma emissão, cada uma com dois toques) estão desligadas até serem ativadas; sem elas o ecrã só lê. É experimentado com testes num PC, um simulador de ecrã e compilação; não foi experimentado contra um emissor real. O ecrã pode também alterar os textos em direto do RDS de um nó e o horário de potência de um emissor; cada editor tem o seu próprio interruptor, ligado de origem, e precisa das ações do operador (desligadas de origem) e de uma conta de administrador ou técnico. O horário é uma simulação, como no NEXUSWAVE-SERVER, e nada chega a um nó; experimentado num PC com o simulador de ecrã e testes, não na placa.

## Capturas de ecrã

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="Estado da cadeia de áudio. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Estado da cadeia de áudio. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="O último minuto do nível de áudio, por baixo dos nós na página Estado. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>O último minuto do nível de áudio, por baixo dos nós na página Estado. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="Áudio de cada nó. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Áudio de cada nó. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="Página MPX. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Página MPX. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="RDS de cada nó. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>RDS de cada nó. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="Edição dos textos RDS em direto no ecrã, com dados inventados." width="60%">
</p>

<p align="center"><em>Edição dos textos RDS em direto no ecrã, com dados inventados.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="Um aviso de emergência no ecrã, com os seus interruptores. Dados inventados; nenhum recetor foi testado." width="60%">
</p>

<p align="center"><em>Um aviso de emergência no ecrã, com os seus interruptores. Dados inventados; nenhum recetor foi testado.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="Ordens ao emissor, com as ações do operador ativadas. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Ordens ao emissor, com as ações do operador ativadas. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="O segundo toque que pede para ligar a RF. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>O segundo toque que pede para ligar a RF. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="Alarmes e histórico. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Alarmes e histórico. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="Sessão do operador. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Sessão do operador. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="Dados do ecrã e do servidor. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Dados do ecrã e do servidor. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="Tema e brilho. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Tema e brilho. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="Rede por cabo e Wi-Fi. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Rede por cabo e Wi-Fi. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="Definições do servidor. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Definições do servidor. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="Atualizações, com um pacote recebido à espera de instalação. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Atualizações, com um pacote recebido à espera de instalação. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="Acerca de. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Acerca de. Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="Estado no tema escuro «Deep blue» (o ecrã começa no branco, prata e azul). Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa." width="60%">
</p>

<p align="center"><em>Estado no tema escuro «Deep blue» (o ecrã começa no branco, prata e azul). Desenhada pelo simulador de ecrã com dados inventados; não é uma fotografia da placa.</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="A página estática do painel aberta num navegador. É uma primeira versão estática: não recebe dados e o firmware ainda não a serve." width="50%">
</p>

<p align="center"><em>A página estática do painel aberta num navegador. É uma primeira versão estática: não recebe dados e o firmware ainda não a serve.</em></p>

## Estado do projeto

🟢 Feito e verificado · 🟡 Funciona, com limites conhecidos · 🟠 Feito em parte ou por verificar · 🔴 Por fazer

| Área | Estado | O que significa aqui |
|---|---|---|
| Software | 🟠 | Escrito em parte: existem as primeiras peças; as restantes funções previstas não estão escritas. |
| Testes | 🟠 | Testes automáticos num PC com dados inventados; sem equipamento real. |
| Hardware | 🟠 | Visto em bancada: o firmware arranca no ecrã e mostra as suas páginas. Não há equipamento de rádio ligado. |
| Documentação | 🟠 | Oito README e primeiras notas; crescerá com o código. |

## Âmbito previsto

- Ecrãs de estado locais
- Ações do operador confirmadas
- Continua a funcionar sem a consola

## Arquitetura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - Arquitetura" width="100%">
</p>

Partes principais: Screen model, Operator actions.

## Estrutura do repositório

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - Estrutura do repositório" width="100%">
</p>

## Primeiros passos

Clone o repositório e execute a verificação e os testes (Python 3.11 ou superior; as restantes ferramentas dependem da linguagem do repositório):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Regras básicas

- Em hardware real, em bancada, só se viu o que o estado acima indica; o resto vem de documentos, testes ou simuladores.
- As proteções críticas são físicas ou de um controlador independente; nenhuma função ou comando as anula e cada nó mantém autonomia local.
- Na bancada, use carga fictícia ou nenhum andar de RF e cumpra a lei do seu país.

## Repositórios relacionados

**NEXUSWAVE** é composto por repositórios independentes. Cada um tem a sua versão, os seus testes e o seu README; esta é a família completa:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentação, marca e gerador de README do NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratos, modelos e esquemas partilhados do NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrato HTTP, WebSocket e MQTT com versão do NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Bibliotecas cliente da API do NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simuladores, vetores de conformidade e bancadas do NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algoritmos DSP reutilizáveis e motores MPX e RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embebido comum dos nós NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Áudio IP para MPX estéreo e RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nó de geração RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nó de processamento de áudio e redundância de fontes
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor e analisador de áudio, MPX e RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetria, alarmes e controlo autorizado de transmissores
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Servidor de API do NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transporte, descoberta e comunicação segura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Serviço de telemetria e alarmes do servidor
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componentes web partilhados e regras de design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Consola web do NEXUSWAVE
* **NEXUSWAVE-HMI-LOCAL** (este repositório) - Ecrã tátil local de operação
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Eletrónica, mecânica e cadeia MPX analógica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilitários de teste, diagnóstico e manutenção
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Instala e atualiza o NEXUSWAVE num computador
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Operação remota e supervisão em Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Operação e supervisão remotas no iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Estado e alarmes num relógio Wear OS

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licença

GPL-3.0-or-later. Ver [LICENSE](LICENSE). Verifique as licenças do código de terceiros antes de o reutilizar.
