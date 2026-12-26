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
  <b>日本語</b> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### 操作用のローカルタッチスクリーン

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**現状:** バージョン 0.0.9。ベンチでは、7 インチの ESP32-P4 画面に書き込んだファームウェアが起動し、各ページを表示します。送信機やノードは接続していないため、画面の値はどれも無線機器から得たものではありません。その他の部分は PC 上のテストと画面シミュレーターで確認しています。

| | |
|---|---|
| テスト | 26 (`ctest`, `unittest`) |

## 概要

NEXUSWAVEは、アナログFM放送を生成、処理、配信、監視、制御するためのノード、サブシステム、ツールからなるモジュール式プラットフォームです。MPXベースバンドを扱い、RFの生成や増幅は行いません。

機器のそばに置き、状態を見て操作する小型タッチ画面です。重要な制御装置ではありません。7 インチ ESP32-P4 基板向けの最初のファームウェアがあり、オーディオチェーンの状態、オーディオ、MPX、RDS、送信機、アラームと履歴、システムの各ページ、設定（8 言語、テーマ、Wi-Fi と有線、サーバー）、GitHub または画面に送ったパッケージからの署名付き更新（どちらも既定で無効）を備えます。操作者の操作（サインイン、アラームの確認、ノードの識別や再起動、送信の開始や停止。いずれも 2 回のタッチが必要）は有効にするまで無効で、無効の間は読み取るだけです。PC 上のテスト、画面シミュレーター、コンパイルで確認しており、実際の送信機に対しては試していません。 画面からは、ノードの RDS ライブテキストと送信機の出力タイムテーブルも変更できます。それぞれのエディターに専用のスイッチがあり、出荷時はオンです。使うには操作者の操作（出荷時はオフ）と、管理者または技術者のアカウントが必要です。タイムテーブルは NEXUSWAVE-SERVER と同じくシミュレーションで、ノードには何も届きません。PC 上の画面シミュレーターとテストで確認しており、基板では試していません。

## スクリーンショット

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="オーディオチェーンの状態。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>オーディオチェーンの状態。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="状態ページのノードの下にある、直近1分の音声レベル。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>状態ページのノードの下にある、直近1分の音声レベル。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="各ノードのオーディオ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>各ノードのオーディオ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="MPX ページ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>MPX ページ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="各ノードの RDS。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>各ノードの RDS。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="画面から RDS の即時テキストを編集（作成したデータ）。" width="60%">
</p>

<p align="center"><em>画面から RDS の即時テキストを編集（作成したデータ）。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="画面の緊急警報とそのスイッチ。データは作成したもので、受信機では未確認。" width="60%">
</p>

<p align="center"><em>画面の緊急警報とそのスイッチ。データは作成したもので、受信機では未確認。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="操作者の操作を有効にした送信機の命令。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>操作者の操作を有効にした送信機の命令。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="RF オンを要求する 2 回目のタッチ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>RF オンを要求する 2 回目のタッチ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="アラームと履歴。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>アラームと履歴。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="操作者のサインイン。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>操作者のサインイン。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="画面とサーバーの情報。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>画面とサーバーの情報。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="テーマと明るさ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>テーマと明るさ。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="有線と Wi-Fi のネットワーク。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>有線と Wi-Fi のネットワーク。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="サーバー設定。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>サーバー設定。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="受信したパッケージのインストールを待つ更新画面。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>受信したパッケージのインストールを待つ更新画面。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="このアプリについて。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>このアプリについて。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="ダークテーマ「Deep blue」の状態画面（画面の初期設定は白・銀・青）。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。" width="60%">
</p>

<p align="center"><em>ダークテーマ「Deep blue」の状態画面（画面の初期設定は白・銀・青）。画面シミュレーターが作成データで描いたもので、基板の写真ではありません。</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="ブラウザーで開いた静的なパネルページ。骨組みだけで、データは届かず、ファームウェアもまだ配信しません。" width="50%">
</p>

<p align="center"><em>ブラウザーで開いた静的なパネルページ。骨組みだけで、データは届かず、ファームウェアもまだ配信しません。</em></p>

## プロジェクトの状況

🟢 完了・検証済み · 🟡 既知の制限付きで動作 · 🟠 一部のみ、または未検証 · 🔴 未対応

| 項目 | 状態 | 意味 |
|---|---|---|
| ソフトウェア | 🟠 | 一部実装済み。最初の部品はありますが、その他の予定機能は未実装です。 |
| テスト | 🟠 | PC上で作成したデータによる自動テスト。実機は使っていません。 |
| ハードウェア | 🟠 | ベンチで確認: ファームウェアは画面で起動し、ページを表示します。無線機器は接続していません。 |
| ドキュメント | 🟠 | 8言語のREADMEと初期メモ。コードとともに拡充します。 |

## 予定する範囲

- ローカルの状態画面
- 確認付きの操作
- コンソールがなくても動作

## アーキテクチャ

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - アーキテクチャ" width="100%">
</p>

主な構成要素: Screen model, Operator actions.

## リポジトリの構成

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - リポジトリの構成" width="100%">
</p>

## 使い始める

リポジトリをクローンし、検査とテストを実行します（Python 3.11以降。その他のツールはリポジトリの言語によります）。

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## 基本ルール

- 実機（ベンチ）で確認したのは上の現状に書かれた内容だけで、それ以外は文書、テスト、シミュレーターに基づきます。
- 重要な保護は物理回路か独立した制御器が担い、どの権限やコマンドでも無効にできません。各ノードは自律性を保ちます。
- ベンチではダミーロードを使うかRF段を接続せず、国の法令を守ってください。

## 関連リポジトリ

**NEXUSWAVE** は独立したリポジトリで構成されています。それぞれに固有のバージョン、テスト、README があります。全体は次のとおりです。

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - NEXUSWAVEのドキュメント、ブランド、README生成ツール
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - NEXUSWAVEの共有コントラクト、モデル、スキーマ
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - NEXUSWAVEのバージョン管理されたHTTP、WebSocket、MQTTの契約
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - NEXUSWAVE APIのクライアントライブラリ
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - NEXUSWAVEのシミュレーター、適合ベクトル、試験ベンチ
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - 再利用可能なDSPアルゴリズムとMPX・RDSエンジン
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - NEXUSWAVEノード共通の組み込みソフトウェア
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP音声からステレオMPXとRDSへ
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - RDS生成ノード
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - 音声処理と音源冗長化のノード
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - 音声・MPX・RDSのモニター兼アナライザー
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - 送信機のテレメトリ、アラーム、権限付き制御
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - NEXUSWAVEのAPIサーバー
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - 転送、検出、安全な通信
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - サーバーのテレメトリ・アラームサービス
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - 共有Webコンポーネントとデザイン規則
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - NEXUSWAVEのWebコンソール
* **NEXUSWAVE-HMI-LOCAL** (このリポジトリ) - 操作用のローカルタッチスクリーン
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - 電子回路、機構、アナログMPX系
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - 試験・診断・保守のユーティリティ
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - コンピューターで NEXUSWAVE を導入・更新
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Androidでの遠隔操作と監視
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - iPhone での遠隔操作と監視
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Wear OSウォッチでの状態とアラーム

## 👤 作者

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## ライセンス

GPL-3.0-or-later。[LICENSE](LICENSE)を参照。第三者のコードを再利用する前にライセンスを確認してください。
