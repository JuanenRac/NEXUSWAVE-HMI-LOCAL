// NEXUSWAVE-HMI-LOCAL - the title and the advice of each alarm of the system and the words of the main and backup reasons, in eight languages.
// Copied from the catalogues of NEXUSWAVE-CORE (alarm_codes.json and redundancy_reasons.json). Pure: tested on a computer; tools/make_fonts.py reads it.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "screen_text.hpp"

namespace nexuswave {

inline constexpr const char* kAlarmCodes[] = {
    "chain_degraded",
    "chain_fault",
    "level_silence",
    "level_high",
    "deviation_high",
    "pilot_low",
    "pilot_high",
    "rds_low",
    "rds_high",
    "temperature_high",
    "buffer_low",
    "buffer_high",
    "rtp_loss_high",
    "clock_drift_high",
    "telemetry_lost",
    "report_attention",
    "report_failed",
    "network_path_down",
};

inline constexpr Row kAlarmTitles[] = {
    {"Signal chain stage degraded", "Etapa de la cadena degradada", "Stufe der Signalkette eingeschränkt", "Étage de la chaîne dégradé", "Stadio della catena degradato", "信号チェーンの段が劣化", "信号链某级性能下降", "Andar da cadeia degradado"},
    {"Signal chain stage failed", "Fallo en una etapa de la cadena", "Ausfall einer Stufe der Signalkette", "Panne d'un étage de la chaîne", "Guasto di uno stadio della catena", "信号チェーンの段が故障", "信号链某级故障", "Falha num andar da cadeia"},
    {"Silence on the audio", "Silencio en el audio", "Stille im Audiosignal", "Silence sur l'audio", "Silenzio sull'audio", "音声が無音", "音频静音", "Silêncio no áudio"},
    {"Audio level too high", "Nivel de audio demasiado alto", "Audiopegel zu hoch", "Niveau audio trop élevé", "Livello audio troppo alto", "音声レベルが高すぎます", "音频电平过高", "Nível de áudio demasiado alto"},
    {"Frequency deviation over the limit", "Desviación de frecuencia por encima del límite", "Frequenzhub über dem Grenzwert", "Excursion de fréquence au-delà de la limite", "Deviazione di frequenza oltre il limite", "周波数偏移が上限超過", "频偏超过限值", "Desvio de frequência acima do limite"},
    {"Stereo pilot too low", "Piloto estéreo demasiado bajo", "Stereo-Pilotton zu niedrig", "Pilote stéréo trop faible", "Pilota stereo troppo basso", "ステレオパイロットが低すぎます", "立体声导频过低", "Piloto estéreo demasiado baixo"},
    {"Stereo pilot too high", "Piloto estéreo demasiado alto", "Stereo-Pilotton zu hoch", "Pilote stéréo trop fort", "Pilota stereo troppo alto", "ステレオパイロットが高すぎます", "立体声导频过高", "Piloto estéreo demasiado alto"},
    {"RDS injection too low", "Inyección RDS demasiado baja", "RDS-Einspeisung zu niedrig", "Injection RDS trop faible", "Iniezione RDS troppo bassa", "RDS注入レベルが低すぎます", "RDS 注入量过低", "Injeção RDS demasiado baixa"},
    {"RDS injection too high", "Inyección RDS demasiado alta", "RDS-Einspeisung zu hoch", "Injection RDS trop forte", "Iniezione RDS troppo alta", "RDS注入レベルが高すぎます", "RDS 注入量过高", "Injeção RDS demasiado alta"},
    {"Temperature too high", "Temperatura demasiado alta", "Temperatur zu hoch", "Température trop élevée", "Temperatura troppo alta", "温度が高すぎます", "温度过高", "Temperatura demasiado alta"},
    {"Audio buffer almost empty", "Búfer de audio casi vacío", "Audiopuffer fast leer", "Tampon audio presque vide", "Buffer audio quasi vuoto", "音声バッファがほぼ空", "音频缓冲区即将耗尽", "Memória intermédia de áudio quase vazia"},
    {"Audio buffer almost full", "Búfer de audio casi lleno", "Audiopuffer fast voll", "Tampon audio presque plein", "Buffer audio quasi pieno", "音声バッファがほぼ満杯", "音频缓冲区即将溢出", "Memória intermédia de áudio quase cheia"},
    {"Too many network packets lost", "Demasiados paquetes de red perdidos", "Zu viele verlorene Netzwerkpakete", "Trop de paquets réseau perdus", "Troppi pacchetti di rete persi", "ネットワークのパケット損失が多すぎます", "网络丢包过多", "Demasiados pacotes de rede perdidos"},
    {"Clock drift too large", "Deriva de reloj demasiado grande", "Taktabweichung zu groß", "Dérive d'horloge trop importante", "Deriva del clock troppo ampia", "クロックのずれが大きすぎます", "时钟漂移过大", "Desvio de relógio demasiado grande"},
    {"No data from the node", "Sin datos del nodo", "Keine Daten vom Knoten", "Aucune donnée du nœud", "Nessun dato dal nodo", "ノードからのデータがありません", "未收到节点数据", "Sem dados do nó"},
    {"A scheduled report needs attention", "Un informe programado pide atención", "Ein geplanter Bericht braucht Aufmerksamkeit", "Un rapport programmé demande de l'attention", "Un rapporto programmato richiede attenzione", "定期レポートに要確認の項目があります", "定时报告需要关注", "Um relatório programado requer atenção"},
    {"A scheduled report was not written", "No se pudo escribir un informe programado", "Ein geplanter Bericht wurde nicht geschrieben", "Un rapport programmé n'a pas été écrit", "Un rapporto programmato non è stato scritto", "定期レポートを書き込めませんでした", "定时报告未能写入", "Não foi possível escrever um relatório programado"},
    {"One network path is down", "Un camino de red caído", "Ein Netzwerkpfad ist ausgefallen", "Un chemin réseau est coupé", "Un percorso di rete è caduto", "ネットワーク経路の片方が断", "一条网络路径中断", "Um caminho de rede caiu"},
};
static_assert(sizeof(kAlarmTitles) / sizeof(kAlarmTitles[0]) == sizeof(kAlarmCodes) / sizeof(kAlarmCodes[0]), "one row for each code");

inline constexpr Row kAlarmActions[] = {
    {"Check the stage that reports it.", "Revise la etapa que lo indica.", "Prüfen Sie die meldende Stufe.", "Vérifiez l'étage concerné.", "Controllare lo stadio che lo segnala.", "報告している段を確認してください。", "请检查报告该状态的环节。", "Verifique o andar que o indica."},
    {"Check the stage and switch to the reserve if there is one.", "Revise la etapa y pase a la reserva si la hay.", "Stufe prüfen und, falls vorhanden, auf die Reserve umschalten.", "Vérifiez l'étage et basculez sur la réserve s'il y en a une.", "Controllare lo stadio e passare alla riserva, se presente.", "段を確認し、予備があれば切り替えてください。", "请检查该环节，如有备用设备请切换。", "Verifique o andar e mude para a reserva, se existir."},
    {"Check the audio source and the link to the node.", "Compruebe la fuente de audio y el enlace con el nodo.", "Audioquelle und Verbindung zum Knoten prüfen.", "Vérifiez la source audio et la liaison avec le nœud.", "Controllare la sorgente audio e il collegamento al nodo.", "音源とノードへの接続を確認してください。", "请检查音源及与节点的链路。", "Verifique a fonte de áudio e a ligação ao nó."},
    {"Lower the input gain or check the limiter.", "Baje la ganancia de entrada o revise el limitador.", "Eingangsverstärkung senken oder den Limiter prüfen.", "Baissez le gain d'entrée ou vérifiez le limiteur.", "Ridurre il guadagno d'ingresso o controllare il limitatore.", "入力ゲインを下げるか、リミッターを確認してください。", "请降低输入增益或检查限幅器。", "Baixe o ganho de entrada ou verifique o limitador."},
    {"Reduce the modulation level and check the limiter.", "Reduzca el nivel de modulación y revise el limitador.", "Modulationspegel verringern und den Limiter prüfen.", "Réduisez le niveau de modulation et vérifiez le limiteur.", "Ridurre il livello di modulazione e controllare il limitatore.", "変調レベルを下げ、リミッターを確認してください。", "请降低调制电平并检查限幅器。", "Reduza o nível de modulação e verifique o limitador."},
    {"Check the stereo coder and the injection setting.", "Revise el codificador estéreo y el ajuste de inyección.", "Stereocoder und Einstellung der Einspeisung prüfen.", "Vérifiez le codeur stéréo et le réglage d'injection.", "Controllare il codificatore stereo e la regolazione di iniezione.", "ステレオエンコーダーと注入量の設定を確認してください。", "请检查立体声编码器和注入量设置。", "Verifique o codificador estéreo e o ajuste de injeção."},
    {"Lower the pilot injection of the stereo coder.", "Baje la inyección de piloto del codificador estéreo.", "Pilot-Einspeisung des Stereocoders verringern.", "Baissez l'injection du pilote du codeur stéréo.", "Ridurre l'iniezione del pilota nel codificatore stereo.", "ステレオエンコーダーのパイロット注入量を下げてください。", "请降低立体声编码器的导频注入量。", "Baixe a injeção do piloto no codificador estéreo."},
    {"Check the RDS generator and its level.", "Revise el generador RDS y su nivel.", "RDS-Generator und dessen Pegel prüfen.", "Vérifiez le générateur RDS et son niveau.", "Controllare il generatore RDS e il suo livello.", "RDS生成器とそのレベルを確認してください。", "请检查 RDS 发生器及其电平。", "Verifique o gerador RDS e o respetivo nível."},
    {"Lower the RDS injection.", "Baje la inyección RDS.", "RDS-Einspeisung verringern.", "Baissez l'injection RDS.", "Ridurre l'iniezione RDS.", "RDSの注入量を下げてください。", "请降低 RDS 注入量。", "Baixe a injeção RDS."},
    {"Check the ventilation of the equipment.", "Revise la ventilación del equipo.", "Belüftung des Geräts prüfen.", "Vérifiez la ventilation de l'équipement.", "Controllare la ventilazione dell'apparato.", "機器の換気を確認してください。", "请检查设备通风。", "Verifique a ventilação do equipamento."},
    {"Check the network link to the source.", "Revise el enlace de red con la fuente.", "Netzwerkverbindung zur Quelle prüfen.", "Vérifiez la liaison réseau avec la source.", "Controllare il collegamento di rete con la sorgente.", "音源とのネットワーク接続を確認してください。", "请检查与音源的网络链路。", "Verifique a ligação de rede à fonte."},
    {"Check the clocks of the source and of the output.", "Revise los relojes de la fuente y de la salida.", "Takte von Quelle und Ausgang prüfen.", "Vérifiez les horloges de la source et de la sortie.", "Controllare i clock della sorgente e dell'uscita.", "音源と出力のクロックを確認してください。", "请检查音源与输出的时钟。", "Verifique os relógios da fonte e da saída."},
    {"Check the network between the source and the node.", "Revise la red entre la fuente y el nodo.", "Netzwerk zwischen Quelle und Knoten prüfen.", "Vérifiez le réseau entre la source et le nœud.", "Controllare la rete tra la sorgente e il nodo.", "音源とノード間のネットワークを確認してください。", "请检查音源与节点之间的网络。", "Verifique a rede entre a fonte e o nó."},
    {"Check the time source of the node.", "Revise la fuente de sincronía del nodo.", "Zeitquelle des Knotens prüfen.", "Vérifiez la source de synchronisation du nœud.", "Controllare la sorgente di sincronismo del nodo.", "ノードの同期元を確認してください。", "请检查节点的同步源。", "Verifique a fonte de sincronismo do nó."},
    {"Check the power and the network of the node.", "Compruebe la alimentación y la red del nodo.", "Stromversorgung und Netzwerk des Knotens prüfen.", "Vérifiez l'alimentation et le réseau du nœud.", "Controllare l'alimentazione e la rete del nodo.", "ノードの電源とネットワークを確認してください。", "请检查节点的供电和网络。", "Verifique a alimentação e a rede do nó."},
    {"Open the report and check the stations it names.", "Abra el informe y revise las emisoras que nombra.", "Bericht öffnen und die genannten Sender prüfen.", "Ouvrez le rapport et vérifiez les stations citées.", "Aprire il rapporto e controllare le emittenti indicate.", "レポートを開き、挙げられた放送局を確認してください。", "请打开报告并检查所列电台。", "Abra o relatório e verifique as emissoras indicadas."},
    {"Check the free space and the data folder of the monitoring service.", "Revise el espacio libre y la carpeta de datos del servicio de monitorización.", "Freien Speicher und Datenordner des Überwachungsdienstes prüfen.", "Vérifiez l'espace libre et le dossier de données du service de surveillance.", "Controllare lo spazio libero e la cartella dati del servizio di monitoraggio.", "監視サービスの空き容量とデータフォルダーを確認してください。", "请检查监控服务的剩余空间和数据文件夹。", "Verifique o espaço livre e a pasta de dados do serviço de monitorização."},
    {"The audio goes on by the other path. Check the cable and the switch of the silent one.", "El audio sigue por el otro camino. Revise el cable y el conmutador del que calla.", "Der Ton läuft über den anderen Pfad weiter. Kabel und Switch des stummen Pfads prüfen.", "L'audio continue par l'autre chemin. Vérifiez le câble et le commutateur du chemin muet.", "L'audio continua sull'altro percorso. Controllare il cavo e lo switch di quello muto.", "音声はもう一方の経路で継続しています。途絶えた経路のケーブルとスイッチを確認してください。", "音频仍通过另一条路径传输。请检查中断路径的网线和交换机。", "O áudio continua pelo outro caminho. Verifique o cabo e o comutador do que está mudo."},
};
static_assert(sizeof(kAlarmActions) / sizeof(kAlarmActions[0]) == sizeof(kAlarmCodes) / sizeof(kAlarmCodes[0]), "one row for each code");

inline constexpr const char* kReasonCodes[] = {
    "no_data",
    "stale",
    "link_lost",
    "fault",
    "silence",
    "not_reported",
    "link_degraded",
    "status_degraded",
    "low_level",
    "manual",
    "operator",
    "main_recovered",
    "peer_disagrees",
    "both_on_air",
    "too_many_switches",
    "flapping",
    "split_brain",
    "ok",
    "degraded",
    "failed",
    "unknown",
};

inline constexpr Row kReasonTexts[] = {
    {"No data yet", "Sin datos todavía", "Noch keine Daten", "Pas encore de données", "Ancora nessun dato", "データがまだありません", "尚无数据", "Ainda sem dados"},
    {"The data is old", "Los datos son antiguos", "Die Daten sind veraltet", "Données trop anciennes", "Dati non aggiornati", "データが古くなっています", "数据已过期", "Os dados são antigos"},
    {"Link lost", "Enlace perdido", "Verbindung verloren", "Liaison perdue", "Collegamento perso", "リンクが切れています", "链路丢失", "Ligação perdida"},
    {"Fault reported", "Fallo notificado", "Fehler gemeldet", "Défaut signalé", "Guasto segnalato", "故障が報告されました", "报告故障", "Avaria comunicada"},
    {"Silence", "Silencio", "Stille", "Silence", "Silenzio", "無音", "静音", "Silêncio"},
    {"State not reported", "Estado no notificado", "Zustand nicht gemeldet", "État non communiqué", "Stato non comunicato", "状態が報告されていません", "状态未上报", "Estado não comunicado"},
    {"Link degraded", "Enlace degradado", "Verbindung eingeschränkt", "Liaison dégradée", "Collegamento degradato", "リンクの品質が低下", "链路质量下降", "Ligação degradada"},
    {"Equipment degraded", "Equipo degradado", "Gerät eingeschränkt", "Équipement dégradé", "Apparato degradato", "機器の性能が低下", "设备性能下降", "Equipamento degradado"},
    {"Low audio level", "Nivel de audio bajo", "Niedriger Audiopegel", "Niveau audio faible", "Livello audio basso", "音声レベルが低い", "音频电平偏低", "Nível de áudio baixo"},
    {"Chosen by hand", "Elegida a mano", "Von Hand gewählt", "Choisi à la main", "Scelta manuale", "手動で選択", "手动选择", "Escolhida à mão"},
    {"By an operator", "Por un operador", "Durch einen Bediener", "Par un opérateur", "Da un operatore", "オペレーターによる操作", "由操作员执行", "Por um operador"},
    {"The main leg recovered", "La rama principal se ha recuperado", "Der Hauptzweig ist wieder in Ordnung", "La voie principale est rétablie", "Il ramo principale si è ripristinato", "主系統が復旧しました", "主路已恢复", "O ramo principal recuperou"},
    {"Another controller selects a different leg", "Otro controlador elige otra rama", "Ein anderer Controller wählt einen anderen Zweig", "Un autre contrôleur choisit une autre voie", "Un altro controllore sceglie un altro ramo", "別のコントローラーが異なる系統を選択", "另一控制器选择了不同的支路", "Outro controlador escolhe outro ramo"},
    {"Both legs are on air", "Las dos ramas están en antena", "Beide Zweige sind auf Sendung", "Les deux voies sont à l'antenne", "Entrambi i rami sono in onda", "両系統が送出中です", "两路同时在播出", "Os dois ramos estão no ar"},
    {"Too many changes of leg", "Demasiados cambios de rama", "Zu viele Umschaltungen", "Trop de changements de voie", "Troppi cambi di ramo", "系統の切り替えが多すぎます", "支路切换过于频繁", "Demasiadas mudanças de ramo"},
    {"Switching keeps repeating", "Conmutación repetida", "Wiederholtes Umschalten", "Basculements répétés", "Commutazione ripetuta", "切り替えの繰り返し", "反复切换", "Comutação repetida"},
    {"The two sides disagree", "Las dos partes no coinciden", "Die beiden Seiten widersprechen sich", "Les deux côtés sont en désaccord", "Le due parti non concordano", "両側の判断が一致しません", "两端判断不一致", "Os dois lados discordam"},
    {"Good", "Correcta", "In Ordnung", "Bon", "Regolare", "良好", "良好", "Bom"},
    {"Degraded", "Degradada", "Eingeschränkt", "Dégradé", "Degradato", "低下", "降级", "Degradado"},
    {"Failed", "Con fallo", "Ausgefallen", "En panne", "Guasto", "障害", "故障", "Com falha"},
    {"Unknown", "Desconocida", "Unbekannt", "Inconnu", "Sconosciuto", "不明", "未知", "Desconhecido"},
};
static_assert(sizeof(kReasonTexts) / sizeof(kReasonTexts[0]) == sizeof(kReasonCodes) / sizeof(kReasonCodes[0]), "one row for each code");

// The sentences the server translates when a screen asks for a language, as NEXUSWAVE-SERVER writes them. The screen does not
// look them up: they are here so that tools/make_fonts.py puts their Japanese and Chinese glyphs in the fonts.
inline constexpr Row kServerMessages[] = {
    {"Emergency warning in the RDS settings of the node; the subcarrier is not generated", "Aviso de emergencia en los ajustes RDS del nodo; la subportadora no se genera", "Notfallwarnung in den RDS-Einstellungen des Knotens; der Unterträger wird nicht erzeugt", "Alerte d'urgence dans les réglages RDS du nœud ; la sous-porteuse n'est pas générée", "Avviso di emergenza nelle impostazioni RDS del nodo; la sottoportante non è generata", "ノードの RDS 設定に緊急警報があります。副搬送波は生成されません", "节点的 RDS 设置中有紧急警报；副载波未生成", "Aviso de emergência nas definições RDS do nó; a subportadora não é gerada"},
    {"Test of the emergency warning in the RDS settings of the node; the subcarrier is not generated", "Prueba del aviso de emergencia en los ajustes RDS del nodo; la subportadora no se genera", "Test der Notfallwarnung in den RDS-Einstellungen des Knotens; der Unterträger wird nicht erzeugt", "Test de l'alerte d'urgence dans les réglages RDS du nœud ; la sous-porteuse n'est pas générée", "Prova dell'avviso di emergenza nelle impostazioni RDS del nodo; la sottoportante non è generata", "ノードの RDS 設定で緊急警報の試験中です。副搬送波は生成されません", "节点的 RDS 设置中正在测试紧急警报；副载波未生成", "Teste do aviso de emergência nas definições RDS do nó; a subportadora não é gerada"},
    {"the network audio stopped arriving", "el audio de red ha dejado de llegar", "das Netzwerkaudio kommt nicht mehr an", "l'audio réseau n'arrive plus", "l'audio di rete non arriva più", "ネットワーク音声が届かなくなりました", "网络音频已停止到达", "o áudio de rede deixou de chegar"},
    {"no packets on network path A", "no llegan paquetes por el camino de red A", "keine Pakete auf Netzwerkpfad A", "aucun paquet sur le chemin réseau A", "nessun pacchetto sul percorso di rete A", "ネットワーク経路 A にパケットがありません", "网络路径 A 上没有数据包", "sem pacotes no caminho de rede A"},
    {"no packets on network path B", "no llegan paquetes por el camino de red B", "keine Pakete auf Netzwerkpfad B", "aucun paquet sur le chemin réseau B", "nessun pacchetto sul percorso di rete B", "ネットワーク経路 B にパケットがありません", "网络路径 B 上没有数据包", "sem pacotes no caminho de rede B"},
    {"no packets on path A", "no llegan paquetes por el camino A", "keine Pakete auf Pfad A", "aucun paquet sur le chemin A", "nessun pacchetto sul percorso A", "経路 A にパケットがありません", "路径 A 上没有数据包", "sem pacotes no caminho A"},
    {"no packets on path B", "no llegan paquetes por el camino B", "keine Pakete auf Pfad B", "aucun paquet sur le chemin B", "nessun pacchetto sul percorso B", "経路 B にパケットがありません", "路径 B 上没有数据包", "sem pacotes no caminho B"},
    {"no packets on path A and B", "no llegan paquetes por el camino A y B", "keine Pakete auf Pfad A und B", "aucun paquet sur le chemin A et B", "nessun pacchetto sul percorso A e B", "経路 A と B にパケットがありません", "路径 A 和 B 上没有数据包", "sem pacotes no caminho A e B"},
};

// The list of alarms in the language of the screen. A server older than this answers it as it always did.
inline std::string alarms_route(int language) {
    const int l = language >= 0 && language < kLanguageCount ? language : 0;
    return std::string("/api/v1/alarms?lang=") + kLanguages[static_cast<std::size_t>(l)];
}

namespace detail {
template <std::size_t N>
inline const char* lookup(const char* const (&keys)[N], const Row* rows, std::string_view code, int language) {
    const int l = language >= 0 && language < kLanguageCount ? language : 0;
    for (std::size_t i = 0; i < N; ++i) {
        if (code == keys[i]) return rows[i][static_cast<std::size_t>(l)];
    }
    return nullptr;
}
}  // namespace detail

// nullptr for a code that is not in the catalogue: the screen then shows the code as it is.
inline const char* alarm_title(std::string_view code, int language) { return detail::lookup(kAlarmCodes, kAlarmTitles, code, language); }
inline const char* alarm_action(std::string_view code, int language) { return detail::lookup(kAlarmCodes, kAlarmActions, code, language); }
inline const char* reason_text(std::string_view code, int language) { return detail::lookup(kReasonCodes, kReasonTexts, code, language); }

// The server and the services end a message made from simulated data with a mark; the screen says it in its own language instead.
inline std::string without_simulated_mark(std::string_view message, bool& simulated) {
    simulated = false;
    for (const std::string_view mark : {std::string_view("[simulated]"), std::string_view("(simulated)")}) {
        if (message.size() >= mark.size() && message.substr(message.size() - mark.size()) == mark) {
            message.remove_suffix(mark.size());
            while (!message.empty() && message.back() == ' ') message.remove_suffix(1);
            simulated = true;
            break;
        }
    }
    return std::string(message);
}

}  // namespace nexuswave
