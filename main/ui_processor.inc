// NEXUSWAVE-HMI-LOCAL - the page of the audio processor (included by ui.cpp). What the server says: its levels, what each stage takes away and its switches.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The page is drawn again when a switch or a preset changes; a new reading only moves the bars and the figures already there.

constexpr int kProcRowWidth = kInnerWidth - 6;
constexpr int kProcNameWidth = 190;
constexpr int kProcValueWidth = 150;
constexpr int kProcBarWidth = kProcRowWidth - kProcNameWidth - kProcValueWidth - 16;
constexpr int kProcBarHeight = 16;
constexpr int kProcSpectrumHeight = 96;

struct ProcessorLevelRow {
    lv_obj_t* bar = nullptr;
    lv_obj_t* peak = nullptr;
    lv_obj_t* value = nullptr;
};

struct ProcessorWidgets {
    ProcessorLevelRow level[4];         // input left and right, output left and right
    ProcessorLevelRow gain[5];          // automatic gain, the three bands and the limiter
    lv_obj_t* figure[5] = {};           // the values of the tiles: loudness, short term, deviation, pilot, RDS
    std::vector<lv_obj_t*> spectrum;
};

ProcessorWidgets g_proc;

const char* ptext(P key) { return nexuswave::ptext(key, language()); }

bool can_change_processor(const State& s) {
    return actions_on(s) && s.session == Session::kSignedIn && processor::role_may_change(s.operator_role) && s.link == Link::kOk && s.processor.ok &&
           s.processor.available;
}

const char* acting_text(processor::Acting acting) {
    switch (acting) {
        case processor::Acting::kActing: return ptext(P::kProcessing);
        case processor::Acting::kOff: return ptext(P::kOff);
        case processor::Acting::kBypassed: return ptext(P::kBypassed);
        case processor::Acting::kStageOff: return ptext(P::kStageOff);
        case processor::Acting::kNoProcessor: break;
    }
    return kDash;
}

// One row: a name, a bar and a figure.
ProcessorLevelRow processor_row(lv_obj_t* parent, const std::string& name, int low, int high, std::uint32_t ink) {
    ProcessorLevelRow out;
    lv_obj_t* line = plain(parent);
    lv_obj_set_size(line, kProcRowWidth, 26);
    lv_obj_t* words = clipped(line, name, kSmall, theme().muted, kProcNameWidth);
    lv_obj_align(words, LV_ALIGN_LEFT_MID, 0, 0);
    out.bar = lv_bar_create(line);
    lv_obj_set_size(out.bar, kProcBarWidth, kProcBarHeight);
    lv_obj_align(out.bar, LV_ALIGN_LEFT_MID, kProcNameWidth + 8, 0);
    if (low < 0 && high > 0) lv_bar_set_mode(out.bar, LV_BAR_MODE_SYMMETRICAL);
    lv_bar_set_range(out.bar, low * 10, high * 10);
    lv_obj_set_style_radius(out.bar, 3, LV_PART_MAIN);
    lv_obj_set_style_radius(out.bar, 3, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(out.bar, color(mix(theme().border, theme().card, 150)), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(out.bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(out.bar, color(ink), LV_PART_INDICATOR);
    out.peak = plain(line);
    lv_obj_set_size(out.peak, 4, kProcBarHeight + 6);
    lv_obj_set_style_bg_color(out.peak, color(theme().text), 0);
    lv_obj_set_style_bg_opa(out.peak, LV_OPA_COVER, 0);
    lv_obj_add_flag(out.peak, LV_OBJ_FLAG_HIDDEN);
    out.value = clipped(line, kDash, kSmall, theme().text, kProcValueWidth);
    lv_obj_set_style_text_align(out.value, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(out.value, LV_ALIGN_RIGHT_MID, 0, 0);
    return out;
}

void set_words(lv_obj_t* label_of, const std::string& words) {
    if (words != lv_label_get_text(label_of)) lv_label_set_text(label_of, words.c_str());
}

void set_level(const ProcessorLevelRow& row_of, const processor::Level& level) {
    if (!std::isfinite(level.peak) || !std::isfinite(level.rms)) {
        lv_bar_set_value(row_of.bar, -600, LV_ANIM_OFF);
        lv_obj_add_flag(row_of.peak, LV_OBJ_FLAG_HIDDEN);
        set_words(row_of.value, kDash);
        return;
    }
    const auto share = [](double dbfs) { return std::max(0.0, std::min(1.0, (dbfs + 60.0) / 60.0)); };
    lv_bar_set_value(row_of.bar, static_cast<int>(std::max(-60.0, level.rms) * 10.0), LV_ANIM_OFF);
    lv_obj_remove_flag(row_of.peak, LV_OBJ_FLAG_HIDDEN);
    lv_obj_align(row_of.peak, LV_ALIGN_LEFT_MID, kProcNameWidth + 8 + static_cast<int>(share(level.peak) * (kProcBarWidth - 4)), 0);
    lv_obj_set_style_bg_color(row_of.peak, color(level.peak > -1.0 ? theme().bad : level.peak > -6.0 ? theme().warning : theme().text), 0);
    set_words(row_of.value, number("%.1f", level.rms) + " / " + number("%.1f", level.peak));
}

// A stage that does not act says why, and its bar is empty.
void set_gain(const ProcessorLevelRow& row_of, processor::Acting acting, double db, bool reduction) {
    if (acting != processor::Acting::kActing || !std::isfinite(db)) {
        lv_bar_set_value(row_of.bar, 0, LV_ANIM_OFF);
        set_words(row_of.value, acting == processor::Acting::kActing ? kDash : acting_text(acting));
        return;
    }
    lv_bar_set_value(row_of.bar, static_cast<int>(db * 10.0), LV_ANIM_OFF);
    set_words(row_of.value, (reduction && db > 0 ? "-" : !reduction && db > 0 ? "+" : "") + number("%.1f", db) + " dB");
}

// Moves what is on the glass to the last reading.
void processor_refresh() {
    if (g_proc.level[0].bar == nullptr) return;
    const processor::State& p = g_state.processor;
    const bool live = g_state.link == Link::kOk && p.ok && p.meters.ok;
    const processor::Meters m = live ? p.meters : processor::Meters{};
    const processor::Level levels[4] = {m.input_left, m.input_right, m.output_left, m.output_right};
    for (int i = 0; i < 4; ++i) set_level(g_proc.level[i], levels[i]);
    set_gain(g_proc.gain[0], processor::acting(p, processor::Stage::kAgc), m.agc_gain_db, false);
    for (int i = 0; i < 3; ++i) set_gain(g_proc.gain[i + 1], processor::acting(p, processor::Stage::kMultiband), m.band_reduction_db[i], true);
    set_gain(g_proc.gain[4], processor::acting(p, processor::Stage::kLimiter), m.limiter_reduction_db, true);
    const double figures[5] = {m.lufs_momentary, m.lufs_short, m.deviation_khz, m.pilot_percent, m.rds_percent};
    static constexpr const char* kUnits[5] = {" LUFS", " LUFS", " kHz", " %", " %"};
    for (int i = 0; i < 5; ++i) {
        if (g_proc.figure[i] == nullptr) continue;
        set_words(g_proc.figure[i], std::isfinite(figures[i]) ? number("%.1f", figures[i]) + kUnits[i] : std::string(kDash));
        lv_obj_set_style_text_color(g_proc.figure[i], color(std::isfinite(figures[i]) ? theme().text : theme().muted), 0);
    }
    for (std::size_t i = 0; i < g_proc.spectrum.size(); ++i) {
        const double db = i < m.spectrum_db.size() ? m.spectrum_db[i] : -120.0;
        const int high = 2 + static_cast<int>(std::max(0.0, std::min(1.0, (db + 72.0) / 72.0)) * (kProcSpectrumHeight - 2));
        lv_obj_set_height(g_proc.spectrum[i], high);
        lv_obj_set_y(g_proc.spectrum[i], kProcSpectrumHeight - high);
    }
}

// A change leaves after two touches on the same button.
void processor_button(lv_obj_t* parent, const std::string& words, bool on, const std::string& body) {
    const bool armed = g_pending.armed("processor:" + body, lv_tick_get());
    lv_obj_t* b = button(parent, armed ? std::string(text(T::kTouchAgain)) : words, armed || on, [body] { touch_processor(body); }, kSmall);
    lv_obj_set_style_min_height(b, 52, 0);
}

// Every adjustment of one part at a time, a step or ten per touch. What was changed leaves together, after two touches.
int g_proc_part = -1;       // a row of kParamWords; -1: none open
std::array<double, processor::kParamCount> g_proc_draft;
bool g_proc_drafted = false;   // the draft was emptied once

void processor_forget_draft() {
    g_proc_draft.fill(NAN);
    g_proc_drafted = true;
}

void processor_adjust(lv_obj_t* panel) {
    if (!g_proc_drafted) processor_forget_draft();
    const processor::State& p = g_state.processor;
    lv_obj_t* o = card(panel, theme().border);
    card_line(o, text(T::kAdjust), theme().muted);
    lv_obj_t* parts = row(o, 8);
    int before = -1;
    for (const processor::Param& param : processor::kParams) {
        if (param.heading == before) continue;
        before = param.heading;
        const int part = param.heading;
        button(parts, processor::param_word(part, language()), g_proc_part == part, [part] {
            g_proc_part = g_proc_part == part ? -1 : part;
            changed();
        }, kSmall);
    }
    for (std::size_t i = 0; i < processor::kParamCount; ++i) {
        const processor::Param& param = processor::kParams[i];
        // what the server already has is no longer a change
        if (std::isfinite(g_proc_draft[i]) && std::fabs(g_proc_draft[i] - p.values[i]) < param.step / 2) g_proc_draft[i] = NAN;
        if (param.heading != g_proc_part) continue;
        const bool typed = std::isfinite(g_proc_draft[i]);
        const double value = typed ? g_proc_draft[i] : p.values[i];
        lv_obj_t* line = row(o, 8);
        clipped(line, processor::param_word(param.label, language()), kSmall, theme().muted, 260);
        const auto step = [line, i, value](const char* words, int steps) {
            button(line, words, false, [i, value, steps] {
                if (!std::isfinite(value)) return;
                g_proc_draft[i] = processor::stepped(processor::kParams[i], value, steps);
                changed();
            }, kSmall);
        };
        step("<<", -10);
        step("<", -1);
        clipped(line, std::isfinite(value) ? processor::param_text(param, value) + " " + param.unit : std::string(kDash), kMedium,
                typed ? theme().warning : theme().text, 190);
        step(">", 1);
        step(">>", 10);
    }
    const std::string body = processor::params_body(g_proc_draft);
    if (body.empty()) return;
    lv_obj_t* bar = row(o, 12);
    processor_button(bar, text(T::kSendChanges), true, body);
    button(bar, text(T::kDiscard), false, [] {
        processor_forget_draft();
        changed();
    }, kSmall);
}

void processor_controls(lv_obj_t* panel) {
    const processor::State& p = g_state.processor;
    if (!actions_on(g_state)) return void(note(panel, T::kActionsOff));
    if (g_state.session != Session::kSignedIn) return void(note(panel, sign_note()));
    if (!processor::role_may_change(g_state.operator_role)) {
        wrapped(panel, ptext(P::kNeedRole), kSmall, theme().muted, kContentWidth);
        return;
    }
    notice_line(panel);
    lv_obj_t* switches = row(panel, 8);
    processor_button(switches, ptext(p.enabled ? P::kPowerOff : P::kPowerOn), false, processor::switch_body("enabled", !p.enabled));
    processor_button(switches, ptext(p.bypass ? P::kBypassOff : P::kBypassOn), p.bypass, processor::switch_body("bypass", !p.bypass));
    lv_obj_t* stages = card(panel, theme().border);
    card_line(stages, ptext(P::kStages), theme().muted);
    lv_obj_t* of_stages = row(stages, 8);
    const struct { const char* name; const char* words; bool on; } kStages[] = {{"agc", ptext(P::kAgc), p.agc},
                                                                              {"multiband", ptext(P::kMultiband), p.multiband},
                                                                              {"limiter", ptext(P::kLimiter), p.limiter},
                                                                              {"true_peak", ptext(P::kTruePeak), p.true_peak}};
    for (const auto& stage : kStages) {
        processor_button(of_stages, std::string(stage.words) + ": " + text(stage.on ? T::kOn : T::kOff), stage.on, processor::stage_body(stage.name, !stage.on));
    }
    lv_obj_t* presets = card(panel, theme().border);
    card_line(presets, ptext(P::kPresets), theme().muted);
    lv_obj_t* of_presets = row(presets, 8);
    for (const std::string& name : p.presets) processor_button(of_presets, name, name == p.preset, processor::preset_body(name));
    processor_adjust(panel);
}

void processor_page(lv_obj_t* panel) {
    title(panel, ptext(P::kTitle));
    if (!connected(panel)) return;
    const processor::State& p = g_state.processor;
    if (!p.ok || !p.available) {
        wrapped(panel, ptext(P::kNone), kMedium, theme().muted, kContentWidth);
        return;
    }
    const processor::Acting whole = processor::acting(p, processor::Stage::kInput);
    const bool acting = whole == processor::Acting::kActing;
    const std::uint32_t mark = acting ? theme().good : whole == processor::Acting::kBypassed ? theme().warning : theme().muted;
    lv_obj_t* state_of = card(panel, mark);
    label(state_of, acting_text(whole), kLarge, mark);
    card_line(state_of, std::string(ptext(P::kPreset)) + ": " + (p.preset.empty() ? std::string(ptext(P::kCustom)) : p.preset), theme().text);
    card_line(state_of, ptext(P::kNoNode), theme().muted);

    lv_obj_t* levels = card(panel, theme().border);
    card_line(levels, ptext(P::kLevels), theme().muted);
    const std::string in = ptext(P::kInput), out = ptext(P::kOutput);
    g_proc.level[0] = processor_row(levels, in + " L", -60, 0, theme().accent);
    g_proc.level[1] = processor_row(levels, in + " R", -60, 0, theme().accent);
    g_proc.level[2] = processor_row(levels, out + " L", -60, 0, theme().good);
    g_proc.level[3] = processor_row(levels, out + " R", -60, 0, theme().good);

    lv_obj_t* gains = card(panel, theme().border);
    card_line(gains, ptext(P::kReduction), theme().muted);
    g_proc.gain[0] = processor_row(gains, ptext(P::kAgc), -24, 18, theme().accent);
    g_proc.gain[1] = processor_row(gains, ptext(P::kLow), 0, 24, theme().warning);
    g_proc.gain[2] = processor_row(gains, ptext(P::kMid), 0, 24, theme().warning);
    g_proc.gain[3] = processor_row(gains, ptext(P::kHigh), 0, 24, theme().warning);
    g_proc.gain[4] = processor_row(gains, ptext(P::kLimiter), 0, 24, theme().bad);

    lv_obj_t* figures = tiles(panel);
    constexpr int kThird = (kContentWidth - 2 * 8) / 3;
    constexpr int kHalf = (kContentWidth - 8) / 2;
    const auto value_of = [](lv_obj_t* tile_of) { return lv_obj_get_child(tile_of, 1); };
    g_proc.figure[0] = value_of(tile(figures, ptext(P::kLoudness), kDash, kHalf, 74));
    g_proc.figure[1] = value_of(tile(figures, ptext(P::kShortTerm), kDash, kHalf, 74));
    g_proc.figure[2] = value_of(tile(figures, text(T::kDeviation), kDash, kThird, 74));
    g_proc.figure[3] = value_of(tile(figures, text(T::kPilot), kDash, kThird, 74));
    g_proc.figure[4] = value_of(tile(figures, "RDS", kDash, kThird, 74));

    const std::size_t bands = p.meters.ok ? p.meters.spectrum_db.size() : 0;
    if (bands > 0) {
        lv_obj_t* spectrum = card(panel, theme().border);
        card_line(spectrum, ptext(P::kSpectrum), theme().muted);
        lv_obj_t* glass = plain(spectrum);
        lv_obj_set_size(glass, kProcRowWidth, kProcSpectrumHeight);
        const int step = kProcRowWidth / static_cast<int>(bands);
        for (std::size_t i = 0; i < bands; ++i) {
            lv_obj_t* b = plain(glass);
            lv_obj_set_size(b, step - 4, 2);
            lv_obj_set_pos(b, static_cast<int>(i) * step + 2, kProcSpectrumHeight - 2);
            lv_obj_set_style_radius(b, 2, 0);
            lv_obj_set_style_bg_color(b, color(theme().accent), 0);
            lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
            g_proc.spectrum.push_back(b);
        }
    }
    processor_controls(panel);
    processor_refresh();
}

std::string processor_print() {
    const processor::State& p = g_state.processor;
    std::string out = std::to_string(p.ok * 512 + p.available * 256 + p.enabled * 128 + p.bypass * 64 + p.processing * 32 + p.agc * 16 + p.multiband * 8 +
                                     p.limiter * 4 + p.true_peak * 2) + p.preset + std::to_string(p.meters.ok ? p.meters.spectrum_db.size() : 0);
    for (const std::string& name : p.presets) out += "," + name;
    for (const double value : p.values) out += "," + std::to_string(value);
    return out + " " + std::to_string(g_edit_serial);
}
