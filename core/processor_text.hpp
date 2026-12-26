// NEXUSWAVE-HMI-LOCAL - the texts of the audio processor page, in the eight languages. Pure: tested on a computer; tools/make_fonts.py reads it to pick the glyphs.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstddef>

#include "screen_text.hpp"

namespace nexuswave {

enum class P : std::size_t {
    kTitle, kNone, kOff, kBypassed, kProcessing, kStageOff, kPowerOn, kPowerOff, kBypassOn, kBypassOff,
    kInput, kOutput, kLevels, kReduction, kAgc, kLow, kMid, kHigh, kLimiter, kMultiband, kTruePeak,
    kSpectrum, kPreset, kPresets, kCustom, kStages, kLoudness, kShortTerm, kNoNode, kNeedRole, kMenu,
    kCount
};

inline constexpr Row kProcessorTexts[] = {
    {"Audio processor", "Procesador de audio", "Audioprozessor", "Processeur audio", "Processore audio", "音声プロセッサー", "音频处理器", "Processador de áudio"},
    {"The server has no audio processor", "El servidor no tiene procesador de audio", "Der Server hat keinen Audioprozessor", "Le serveur n'a pas de processeur audio", "Il server non ha un processore audio", "サーバーに音声プロセッサーはありません", "服务器没有音频处理器", "O servidor não tem processador de áudio"},
    {"Switched off", "Apagado", "Ausgeschaltet", "Éteint", "Spento", "オフ", "已关闭", "Desligado"},
    {"Bypassed", "En bypass", "Überbrückt", "Contourné", "In bypass", "バイパス中", "已旁通", "Em bypass"},
    {"Processing", "Procesando", "Verarbeitet", "Traitement en cours", "In elaborazione", "処理中", "处理中", "A processar"},
    {"Stage off", "Etapa apagada", "Stufe aus", "Étage désactivé", "Stadio spento", "段オフ", "该级已关闭", "Andar desligado"},
    {"Switch on", "Encender", "Einschalten", "Allumer", "Accendi", "オンにする", "开启", "Ligar"},
    {"Switch off", "Apagar", "Ausschalten", "Éteindre", "Spegni", "オフにする", "关闭", "Desligar"},
    {"Bypass", "Poner bypass", "Überbrücken", "Contourner", "Attiva bypass", "バイパスする", "启用旁通", "Ativar bypass"},
    {"End the bypass", "Quitar bypass", "Überbrückung aufheben", "Arrêter le contournement", "Togli bypass", "バイパス解除", "取消旁通", "Desativar bypass"},
    {"Input", "Entrada", "Eingang", "Entrée", "Ingresso", "入力", "输入", "Entrada"},
    {"Output", "Salida", "Ausgang", "Sortie", "Uscita", "出力", "输出", "Saída"},
    {"Levels (RMS and peak, dBFS)", "Niveles (RMS y pico, dBFS)", "Pegel (RMS und Spitze, dBFS)", "Niveaux (RMS et crête, dBFS)", "Livelli (RMS e picco, dBFS)", "レベル（RMSとピーク、dBFS）", "电平（RMS 与峰值，dBFS）", "Níveis (RMS e pico, dBFS)"},
    {"Gain and reduction (dB)", "Ganancia y reducción (dB)", "Verstärkung und Reduktion (dB)", "Gain et réduction (dB)", "Guadagno e riduzione (dB)", "ゲインと圧縮量（dB）", "增益与衰减（dB）", "Ganho e redução (dB)"},
    {"Automatic gain", "Ganancia automática", "Automatische Verstärkung", "Gain automatique", "Guadagno automatico", "自動ゲイン", "自动增益", "Ganho automático"},
    {"Low band", "Graves", "Tiefen", "Graves", "Bassi", "低域", "低频段", "Graves"},
    {"Mid band", "Medios", "Mitten", "Médiums", "Medi", "中域", "中频段", "Médios"},
    {"High band", "Agudos", "Höhen", "Aigus", "Acuti", "高域", "高频段", "Agudos"},
    {"Limiter", "Limitador", "Limiter", "Limiteur", "Limitatore", "リミッター", "限幅器", "Limitador"},
    {"Multiband", "Multibanda", "Multiband", "Multibande", "Multibanda", "マルチバンド", "多频段", "Multibanda"},
    {"True peak", "Pico real", "True Peak", "Crête vraie", "Picco reale", "トゥルーピーク", "真实峰值", "Pico real"},
    {"Output spectrum", "Espectro de salida", "Ausgangsspektrum", "Spectre de sortie", "Spettro di uscita", "出力スペクトラム", "输出频谱", "Espectro de saída"},
    {"Preset", "Preajuste", "Voreinstellung", "Préréglage", "Preimpostazione", "プリセット", "预设", "Predefinição"},
    {"Presets", "Preajustes", "Voreinstellungen", "Préréglages", "Preimpostazioni", "プリセット一覧", "预设列表", "Predefinições"},
    {"Own settings", "Ajustes propios", "Eigene Werte", "Réglages personnalisés", "Impostazioni proprie", "独自の設定", "自定义设置", "Ajustes próprios"},
    {"Stages", "Etapas", "Stufen", "Étages", "Stadi", "処理段", "处理级", "Andares"},
    {"Loudness (LUFS)", "Sonoridad (LUFS)", "Lautheit (LUFS)", "Sonie (LUFS)", "Loudness (LUFS)", "ラウドネス（LUFS）", "响度（LUFS）", "Sonoridade (LUFS)"},
    {"Short term", "Corto plazo", "Kurzzeit", "Court terme", "Breve termine", "短期", "短期", "Curto prazo"},
    {"The server keeps these settings; no node applies them yet.", "El servidor guarda estos ajustes; todavía ningún nodo los aplica.", "Der Server speichert diese Werte; noch wendet kein Knoten sie an.", "Le serveur conserve ces réglages ; aucun nœud ne les applique encore.", "Il server conserva queste impostazioni; nessun nodo le applica ancora.", "設定はサーバーに保存されます。適用するノードはまだありません。", "设置保存在服务器上；目前还没有节点应用它们。", "O servidor guarda estes ajustes; ainda nenhum nó os aplica."},
    {"Changes need an administrator or technician account", "Los cambios necesitan una cuenta de administrador o técnico", "Änderungen benötigen ein Administrator- oder Technikerkonto", "Les changements exigent un compte administrateur ou technicien", "Le modifiche richiedono un account amministratore o tecnico", "変更には管理者か技術者のアカウントが必要です", "修改需要管理员或技术员账户", "As alterações exigem uma conta de administrador ou técnico"},
    {"Processor", "Procesador", "Prozessor", "Processeur", "Processore", "プロセッサー", "处理器", "Processador"},
};
static_assert(sizeof(kProcessorTexts) / sizeof(kProcessorTexts[0]) == static_cast<std::size_t>(P::kCount), "one row for each key, in the order of the enum");

inline const char* ptext(P key, int language) {
    return kProcessorTexts[static_cast<std::size_t>(key)][static_cast<std::size_t>(language >= 0 && language < kLanguageCount ? language : 0)];
}

}  // namespace nexuswave
