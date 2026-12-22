// NEXUSWAVE-HMI-LOCAL - every text of the screen, in eight languages. Pure: tested on a computer; tools/make_fonts.py reads it to pick the Japanese and Chinese glyphs.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "settings.hpp"

namespace nexuswave {

inline constexpr std::array<const char*, kLanguageCount> kLanguages{"en", "es", "de", "fr", "it", "ja", "zh", "pt"};
inline constexpr std::array<const char*, kLanguageCount> kLanguageNames{"English", "Español", "Deutsch", "Français", "Italiano", "日本語", "中文", "Português"};

enum class T : std::size_t {
    kStatus, kSettings, kBack, kSave, kCancel,
    kLanguage, kTheme, kBrightness, kNetwork, kServer, kUpdates, kAbout,
    kWifiName, kPassword, kSearch, kSearching, kNoNetworks, kFixedAddress, kAddress, kMask, kGateway, kDns, kCable, kWifi, kNotConnected,
    kServerHost, kPort, kReadToken, kRefresh, kNotConfigured, kConnected, kNoAnswer, kRefused, kBadAnswer,
    kChainOk, kChainDegraded, kChainFault, kChainNoData, kNoNodes, kSimulated, kReadOnly, kLevel, kDrift, kLost, kReceived, kLimiterOn, kLimiterOff, kLimiterActing, kMoreNodes,
    kFromGithub, kFromPackage, kOff, kOn, kCheckNow, kChecking, kUpToDate, kAvailable, kInstall, kTouchAgain, kInstalling, kRestarting,
    kOpenWindow, kCloseWindow, kSendTo, kCode, kSecondsLeft, kReceivedOk, kUpdateFailed, kUpdateOffNote, kSigned,
    kVersion, kBoard, kLicense, kRestart, kDevice, kSend,
    kCount
};

using Row = std::array<const char*, kLanguageCount>;

inline constexpr Row kTexts[] = {
    {"Status", "Estado", "Status", "État", "Stato", "状態", "状态", "Estado"},
    {"Settings", "Ajustes", "Einstellungen", "Réglages", "Impostazioni", "設定", "设置", "Definições"},
    {"Back", "Volver", "Zurück", "Retour", "Indietro", "戻る", "返回", "Voltar"},
    {"Save", "Guardar", "Speichern", "Enregistrer", "Salva", "保存", "保存", "Guardar"},
    {"Cancel", "Cancelar", "Abbrechen", "Annuler", "Annulla", "キャンセル", "取消", "Cancelar"},
    {"Language", "Idioma", "Sprache", "Langue", "Lingua", "言語", "语言", "Idioma"},
    {"Theme", "Tema", "Farbschema", "Thème", "Tema", "テーマ", "主题", "Tema"},
    {"Brightness", "Brillo", "Helligkeit", "Luminosité", "Luminosità", "明るさ", "亮度", "Brilho"},
    {"Network", "Red", "Netzwerk", "Réseau", "Rete", "ネットワーク", "网络", "Rede"},
    {"Server", "Servidor", "Server", "Serveur", "Server", "サーバー", "服务器", "Servidor"},
    {"Updates", "Actualizaciones", "Updates", "Mises à jour", "Aggiornamenti", "更新", "更新", "Atualizações"},
    {"About", "Acerca de", "Info", "À propos", "Informazioni", "情報", "关于", "Acerca de"},
    {"Wi-Fi name", "Nombre de la Wi-Fi", "WLAN-Name", "Nom du Wi-Fi", "Nome Wi-Fi", "Wi-Fi名", "Wi-Fi 名称", "Nome do Wi-Fi"},
    {"Password", "Contraseña", "Passwort", "Mot de passe", "Password", "パスワード", "密码", "Palavra-passe"},
    {"Search", "Buscar", "Suchen", "Rechercher", "Cerca", "検索", "搜索", "Procurar"},
    {"Searching...", "Buscando...", "Suche läuft...", "Recherche...", "Ricerca...", "検索中...", "正在搜索...", "A procurar..."},
    {"No networks found", "No se ha encontrado ninguna red", "Kein Netz gefunden", "Aucun réseau trouvé", "Nessuna rete trovata", "ネットワークがありません", "未找到网络", "Nenhuma rede encontrada"},
    {"Fixed address", "Dirección fija", "Feste Adresse", "Adresse fixe", "Indirizzo fisso", "固定アドレス", "固定地址", "Endereço fixo"},
    {"IP address", "Dirección IP", "IP-Adresse", "Adresse IP", "Indirizzo IP", "IPアドレス", "IP 地址", "Endereço IP"},
    {"Mask", "Máscara", "Netzmaske", "Masque", "Maschera", "サブネットマスク", "子网掩码", "Máscara"},
    {"Gateway", "Puerta de enlace", "Gateway", "Passerelle", "Gateway", "ゲートウェイ", "网关", "Gateway"},
    {"DNS", "DNS", "DNS", "DNS", "DNS", "DNS", "DNS", "DNS"},
    {"Cable", "Cable", "Kabel", "Câble", "Cavo", "有線", "有线", "Cabo"},
    {"Wi-Fi", "Wi-Fi", "WLAN", "Wi-Fi", "Wi-Fi", "Wi-Fi", "Wi-Fi", "Wi-Fi"},
    {"Not connected", "Sin conexión", "Nicht verbunden", "Non connecté", "Non connesso", "未接続", "未连接", "Sem ligação"},
    {"Server address", "Dirección del servidor", "Serveradresse", "Adresse du serveur", "Indirizzo del server", "サーバーのアドレス", "服务器地址", "Endereço do servidor"},
    {"Port", "Puerto", "Port", "Port", "Porta", "ポート", "端口", "Porta"},
    {"Read token (if the server asks)", "Token de lectura (si el servidor lo pide)", "Lese-Token (falls der Server es verlangt)", "Jeton de lecture (si le serveur le demande)", "Token di lettura (se il server lo chiede)", "読み取りトークン（必要な場合）", "读取令牌（如服务器要求）", "Token de leitura (se o servidor pedir)"},
    {"Seconds between readings", "Segundos entre lecturas", "Sekunden zwischen Abfragen", "Secondes entre lectures", "Secondi tra le letture", "読み取り間隔（秒）", "读取间隔（秒）", "Segundos entre leituras"},
    {"No server set", "Sin servidor configurado", "Kein Server eingestellt", "Aucun serveur configuré", "Nessun server impostato", "サーバー未設定", "未设置服务器", "Sem servidor definido"},
    {"Server connected", "Servidor conectado", "Server verbunden", "Serveur connecté", "Server connesso", "サーバー接続中", "服务器已连接", "Servidor ligado"},
    {"The server does not answer", "El servidor no responde", "Der Server antwortet nicht", "Le serveur ne répond pas", "Il server non risponde", "サーバーが応答しません", "服务器无响应", "O servidor não responde"},
    {"The server refuses the token", "El servidor rechaza el token", "Der Server lehnt das Token ab", "Le serveur refuse le jeton", "Il server rifiuta il token", "トークンが拒否されました", "服务器拒绝令牌", "O servidor recusa o token"},
    {"Answer not understood", "Respuesta no entendida", "Antwort nicht verstanden", "Réponse incomprise", "Risposta non compresa", "応答を解釈できません", "无法解析响应", "Resposta não compreendida"},
    {"Chain working", "Cadena funcionando", "Kette in Ordnung", "Chaîne opérationnelle", "Catena funzionante", "チェーン正常", "链路正常", "Cadeia a funcionar"},
    {"Chain degraded", "Cadena degradada", "Kette beeinträchtigt", "Chaîne dégradée", "Catena degradata", "チェーン性能低下", "链路降级", "Cadeia degradada"},
    {"Chain fault", "Fallo en la cadena", "Fehler in der Kette", "Défaut de la chaîne", "Guasto nella catena", "チェーン異常", "链路故障", "Falha na cadeia"},
    {"No data", "Sin datos", "Keine Daten", "Pas de données", "Nessun dato", "データなし", "无数据", "Sem dados"},
    {"The server lists no node", "El servidor no lista ningún nodo", "Der Server meldet keinen Knoten", "Le serveur ne liste aucun nœud", "Il server non elenca nodi", "ノードがありません", "服务器未列出节点", "O servidor não lista nenhum nó"},
    {"SIMULATED DATA", "DATOS SIMULADOS", "SIMULIERTE DATEN", "DONNÉES SIMULÉES", "DATI SIMULATI", "シミュレーションデータ", "模拟数据", "DADOS SIMULADOS"},
    {"Read only: the screen sends no order", "Solo lectura: la pantalla no envía órdenes", "Nur Anzeige: der Bildschirm sendet keine Befehle", "Lecture seule : l'écran n'envoie aucun ordre", "Sola lettura: lo schermo non invia comandi", "表示専用：命令は送りません", "只读：屏幕不发送任何指令", "Só leitura: o ecrã não envia ordens"},
    {"Level", "Nivel", "Pegel", "Niveau", "Livello", "レベル", "电平", "Nível"},
    {"Clock drift", "Deriva de reloj", "Taktabweichung", "Dérive d'horloge", "Deriva dell'orologio", "クロックのずれ", "时钟偏移", "Desvio do relógio"},
    {"Lost", "Perdidos", "Verloren", "Perdus", "Persi", "損失", "丢包", "Perdidos"},
    {"Received", "Recibidos", "Empfangen", "Reçus", "Ricevuti", "受信", "已接收", "Recebidos"},
    {"Peak limiter on", "Limitador de picos activado", "Spitzenbegrenzer ein", "Limiteur de crêtes activé", "Limitatore di picco attivo", "ピークリミッター有効", "峰值限幅器开启", "Limitador de picos ligado"},
    {"Peak limiter off", "Limitador de picos apagado", "Spitzenbegrenzer aus", "Limiteur de crêtes désactivé", "Limitatore di picco spento", "ピークリミッター無効", "峰值限幅器关闭", "Limitador de picos desligado"},
    {"Peak limiter acting", "Limitador de picos actuando", "Spitzenbegrenzer greift", "Limiteur de crêtes en action", "Limitatore di picco in azione", "ピークリミッター動作中", "峰值限幅中", "Limitador de picos a atuar"},
    {"more nodes not shown", "nodos más sin mostrar", "weitere Knoten nicht gezeigt", "autres nœuds non affichés", "altri nodi non mostrati", "件のノードは非表示", "个节点未显示", "nós não apresentados"},
    {"From GitHub", "Desde GitHub", "Von GitHub", "Depuis GitHub", "Da GitHub", "GitHubから", "来自 GitHub", "A partir do GitHub"},
    {"From a package sent to the screen", "Desde un paquete enviado a la pantalla", "Aus einem an den Bildschirm gesendeten Paket", "Depuis un paquet envoyé à l'écran", "Da un pacchetto inviato allo schermo", "画面に送るパッケージから", "来自发送到屏幕的软件包", "A partir de um pacote enviado para o ecrã"},
    {"Off", "Apagado", "Aus", "Désactivé", "Spento", "オフ", "关", "Desligado"},
    {"On", "Encendido", "Ein", "Activé", "Acceso", "オン", "开", "Ligado"},
    {"Check now", "Buscar ahora", "Jetzt prüfen", "Vérifier", "Controlla ora", "今すぐ確認", "立即检查", "Verificar agora"},
    {"Checking...", "Comprobando...", "Wird geprüft...", "Vérification...", "Controllo...", "確認中...", "正在检查...", "A verificar..."},
    {"Up to date", "Al día", "Aktuell", "À jour", "Aggiornato", "最新です", "已是最新", "Atualizado"},
    {"New version available", "Hay una versión nueva", "Neue Version verfügbar", "Nouvelle version disponible", "Nuova versione disponibile", "新しいバージョンがあります", "有新版本", "Há uma versão nova"},
    {"Install", "Instalar", "Installieren", "Installer", "Installa", "インストール", "安装", "Instalar"},
    {"Touch again to confirm", "Toque otra vez para confirmar", "Zum Bestätigen erneut tippen", "Touchez à nouveau pour confirmer", "Tocca di nuovo per confermare", "もう一度タッチして確定", "再次触摸以确认", "Toque novamente para confirmar"},
    {"Installing, do not cut the power", "Instalando, no quite la corriente", "Installation läuft, Strom nicht trennen", "Installation, ne coupez pas le courant", "Installazione, non togliere corrente", "インストール中、電源を切らないで", "正在安装，请勿断电", "A instalar, não corte a corrente"},
    {"Restarting...", "Reiniciando...", "Neustart...", "Redémarrage...", "Riavvio...", "再起動中...", "正在重启...", "A reiniciar..."},
    {"Receive a package", "Recibir un paquete", "Paket empfangen", "Recevoir un paquet", "Ricevi un pacchetto", "パッケージを受信", "接收软件包", "Receber um pacote"},
    {"Stop receiving", "Dejar de recibir", "Empfang beenden", "Arrêter la réception", "Interrompi ricezione", "受信を停止", "停止接收", "Parar a receção"},
    {"On a computer of this network, open", "En un ordenador de esta red, abra", "An einem Rechner in diesem Netz öffnen", "Sur un ordinateur de ce réseau, ouvrez", "Su un computer di questa rete, apri", "同じネットワークのPCで開く", "在同一网络的电脑上打开", "Num computador desta rede, abra"},
    {"Code", "Código", "Code", "Code", "Codice", "コード", "代码", "Código"},
    {"seconds left", "segundos restantes", "Sekunden übrig", "secondes restantes", "secondi rimasti", "秒", "秒后关闭", "segundos restantes"},
    {"Package received and verified", "Paquete recibido y verificado", "Paket empfangen und geprüft", "Paquet reçu et vérifié", "Pacchetto ricevuto e verificato", "パッケージを受信し検証しました", "软件包已接收并验证", "Pacote recebido e verificado"},
    {"Update refused", "Actualización rechazada", "Update abgelehnt", "Mise à jour refusée", "Aggiornamento rifiutato", "更新は拒否されました", "更新被拒绝", "Atualização recusada"},
    {"Both ways are off until they are switched on here.", "Las dos vías están apagadas hasta que se encienden aquí.", "Beide Wege sind aus, bis sie hier eingeschaltet werden.", "Les deux voies restent désactivées jusqu'à leur activation ici.", "Le due vie sono spente finché non si attivano qui.", "どちらの方法も、ここで有効にするまでオフです。", "两种方式在此开启前均为关闭。", "As duas vias ficam desligadas até serem ligadas aqui."},
    {"Only images with a valid signature are installed.", "Solo se instalan imágenes con una firma válida.", "Nur Abbilder mit gültiger Signatur werden installiert.", "Seules les images avec une signature valide sont installées.", "Si installano solo immagini con firma valida.", "正しい署名のあるイメージだけをインストールします。", "仅安装签名有效的固件。", "Só são instaladas imagens com assinatura válida."},
    {"Version", "Versión", "Version", "Version", "Versione", "バージョン", "版本", "Versão"},
    {"Board", "Placa", "Platine", "Carte", "Scheda", "ボード", "主板", "Placa"},
    {"Free software, GPL 3.0 or later", "Software libre, GPL 3.0 o posterior", "Freie Software, GPL 3.0 oder neuer", "Logiciel libre, GPL 3.0 ou ultérieure", "Software libero, GPL 3.0 o successiva", "フリーソフトウェア（GPL 3.0以降）", "自由软件，GPL 3.0 或更高版本", "Software livre, GPL 3.0 ou posterior"},
    {"Restart", "Reiniciar", "Neu starten", "Redémarrer", "Riavvia", "再起動", "重启", "Reiniciar"},
    {"Screen", "Pantalla", "Bildschirm", "Écran", "Schermo", "画面", "屏幕", "Ecrã"},
    {"Send", "Enviar", "Senden", "Envoyer", "Invia", "送信", "发送", "Enviar"},
};
static_assert(sizeof(kTexts) / sizeof(kTexts[0]) == static_cast<std::size_t>(T::kCount), "one row for each key, in the order of the enum");

inline const char* tr(T key, int language) {
    const int l = language >= 0 && language < kLanguageCount ? language : 0;
    return kTexts[static_cast<std::size_t>(key)][static_cast<std::size_t>(l)];
}

}  // namespace nexuswave
