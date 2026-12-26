// NEXUSWAVE-HMI-LOCAL - every adjustment of the audio processor: its name on the server, its range and its words, as in NEXUSWAVE-STUDIO. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>

namespace nexuswave::processor {

struct Param {
    const char* name;
    int heading, label;   // rows of kParamWords
    double low, high, step;
    const char* unit;
};

inline constexpr std::size_t kParamCount = 28;
inline constexpr Param kParams[kParamCount] = {
    {"input_gain_db", 0, 8, -24.0, 24.0, 0.5, "dB"},
    {"agc_target_db", 1, 9, -36.0, -6.0, 0.5, "dBFS"},
    {"agc_max_boost_db", 1, 10, 0.0, 18.0, 0.5, "dB"},
    {"agc_max_cut_db", 1, 11, 0.0, 24.0, 0.5, "dB"},
    {"agc_gate_db", 1, 12, -70.0, -30.0, 1.0, "dBFS"},
    {"agc_attack_ms", 1, 13, 50.0, 5000.0, 50.0, "ms"},
    {"agc_release_ms", 1, 14, 200.0, 20000.0, 100.0, "ms"},
    {"crossover_low_hz", 2, 15, 60.0, 500.0, 5.0, "Hz"},
    {"crossover_high_hz", 2, 16, 1500.0, 8000.0, 50.0, "Hz"},
    {"low_threshold_db", 3, 17, -48.0, 0.0, 0.5, "dB"},
    {"low_ratio", 3, 18, 1.0, 10.0, 0.1, ":1"},
    {"low_attack_ms", 3, 13, 0.5, 200.0, 0.5, "ms"},
    {"low_release_ms", 3, 14, 10.0, 2000.0, 10.0, "ms"},
    {"low_makeup_db", 3, 19, 0.0, 12.0, 0.5, "dB"},
    {"mid_threshold_db", 4, 17, -48.0, 0.0, 0.5, "dB"},
    {"mid_ratio", 4, 18, 1.0, 10.0, 0.1, ":1"},
    {"mid_attack_ms", 4, 13, 0.5, 200.0, 0.5, "ms"},
    {"mid_release_ms", 4, 14, 10.0, 2000.0, 10.0, "ms"},
    {"mid_makeup_db", 4, 19, 0.0, 12.0, 0.5, "dB"},
    {"high_threshold_db", 5, 17, -48.0, 0.0, 0.5, "dB"},
    {"high_ratio", 5, 18, 1.0, 10.0, 0.1, ":1"},
    {"high_attack_ms", 5, 13, 0.5, 200.0, 0.5, "ms"},
    {"high_release_ms", 5, 14, 10.0, 2000.0, 10.0, "ms"},
    {"high_makeup_db", 5, 19, 0.0, 12.0, 0.5, "dB"},
    {"output_gain_db", 6, 8, -24.0, 12.0, 0.5, "dB"},
    {"ceiling_db", 7, 20, -12.0, 0.0, 0.1, "dBFS"},
    {"limiter_attack_ms", 7, 21, 0.2, 5.0, 0.1, "ms"},
    {"limiter_release_ms", 7, 14, 10.0, 1000.0, 10.0, "ms"},
};

inline constexpr std::array<const char*, 8> kParamWords[] = {
    {"Input gain", "Ganancia de entrada", "Eingangsverstärkung", "Gain d'entrée", "Guadagno di ingresso", "入力ゲイン", "输入增益", "Ganho de entrada"},
    {"Automatic gain control", "Control automático de ganancia", "Automatische Verstärkungsregelung", "Contrôle automatique de gain", "Controllo automatico del guadagno", "自動ゲイン制御", "自动增益控制", "Controlo automático de ganho"},
    {"Crossovers", "Cortes", "Trennfrequenzen", "Fréquences de coupure", "Tagli", "クロスオーバー", "分频点", "Cortes"},
    {"Low band", "Banda grave", "Tiefenband", "Bande grave", "Banda bassa", "低域バンド", "低频段", "Banda grave"},
    {"Mid band", "Banda media", "Mittenband", "Bande médium", "Banda media", "中域バンド", "中频段", "Banda média"},
    {"High band", "Banda aguda", "Höhenband", "Bande aiguë", "Banda alta", "高域バンド", "高频段", "Banda aguda"},
    {"Output gain", "Ganancia de salida", "Ausgangsverstärkung", "Gain de sortie", "Guadagno di uscita", "出力ゲイン", "输出增益", "Ganho de saída"},
    {"Look-ahead limiter", "Limitador con anticipación", "Vorausschauender Limiter", "Limiteur à anticipation", "Limiter con anticipo", "先読みリミッター", "前视限幅器", "Limitador com antecipação"},
    {"Gain", "Ganancia", "Verstärkung", "Gain", "Guadagno", "ゲイン", "增益", "Ganho"},
    {"Target level", "Nivel objetivo", "Zielpegel", "Niveau cible", "Livello obiettivo", "目標レベル", "目标电平", "Nível alvo"},
    {"Most boost", "Subida máxima", "Maximale Anhebung", "Hausse maximale", "Aumento massimo", "最大増幅", "最大提升", "Subida máxima"},
    {"Most cut", "Bajada máxima", "Maximale Absenkung", "Baisse maximale", "Riduzione massima", "最大減衰", "最大衰减", "Descida máxima"},
    {"Gate", "Puerta", "Gate", "Porte", "Gate", "ゲート", "门限", "Porta"},
    {"Attack", "Ataque", "Attack", "Attaque", "Attacco", "アタック", "启动时间", "Ataque"},
    {"Release", "Relajación", "Release", "Relâchement", "Rilascio", "リリース", "释放时间", "Libertação"},
    {"Low crossover", "Corte bajo", "Untere Trennfrequenz", "Coupure basse", "Taglio basso", "低域クロスオーバー", "低分频点", "Corte inferior"},
    {"High crossover", "Corte alto", "Obere Trennfrequenz", "Coupure haute", "Taglio alto", "高域クロスオーバー", "高分频点", "Corte superior"},
    {"Threshold", "Umbral", "Schwelle", "Seuil", "Soglia", "しきい値", "阈值", "Limiar"},
    {"Ratio", "Relación", "Verhältnis", "Rapport", "Rapporto", "レシオ", "压缩比", "Rácio"},
    {"Make-up gain", "Ganancia de compensación", "Aufholverstärkung", "Gain de rattrapage", "Guadagno di compensazione", "メイクアップゲイン", "补偿增益", "Ganho de compensação"},
    {"Ceiling", "Techo", "Obergrenze", "Plafond", "Tetto", "上限", "上限", "Teto"},
    {"Look-ahead", "Anticipación", "Vorausschau", "Anticipation", "Anticipo", "先読み", "前视时间", "Antecipação"},
};

inline const char* param_word(int row, int language) {
    return kParamWords[row][static_cast<std::size_t>(language >= 0 && language < 8 ? language : 0)];
}

// One step up or down, kept inside the range and on a whole number of steps.
inline double stepped(const Param& p, double value, int steps) {
    const double next = std::round((value + steps * p.step) / p.step) * p.step;
    return std::max(p.low, std::min(p.high, next));
}

inline std::string param_text(const Param& p, double value) {
    char out[32];
    std::snprintf(out, sizeof out, "%.*f", p.step < 1.0 ? 1 : 0, value);
    return out;
}

// The body of PUT /api/v1/processor with what was changed (NaN: not changed); "" when nothing was.
inline std::string params_body(const std::array<double, kParamCount>& changed) {
    std::string out;
    for (std::size_t i = 0; i < kParamCount; ++i) {
        if (!std::isfinite(changed[i])) continue;
        out += out.empty() ? "{\"settings\":{" : ",";
        out += std::string("\"") + kParams[i].name + "\":" + param_text(kParams[i], changed[i]);
    }
    return out.empty() ? out : out + "}}";
}

}  // namespace nexuswave::processor
