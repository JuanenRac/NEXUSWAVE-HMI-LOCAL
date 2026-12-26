// NEXUSWAVE-HMI-LOCAL - the pages that change something: the live texts of the RDS and the power timetable of a node. Part of ui.cpp (it is included inside its
// namespace and uses its pieces). Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// A change is made on a copy of what the server said; nothing leaves the screen until "Send changes" is touched twice. Editing needs its switch (off from the
// factory), the operator actions and an administrator or technician account. Nothing here switches RF on.

json::Value g_work;          // the copy being changed
std::string g_base;          // the server's text it was copied from
std::string g_work_key;      // of which page and node it is
int g_open_slot = -1;        // the slot being edited
std::string g_open_list;     // "ps" or "radiotext": the list of the entry being edited, "" none
int g_open_entry = -1;
std::string g_hand_watts;    // the power typed for a choice by hand
std::uint32_t g_edit_serial = 0;

edit::Target page_target(Page page) { return page == Page::kRdsEdit ? edit::Target::kRds : page == Page::kPowerEdit ? edit::Target::kPower : edit::Target::kNone; }

bool dirty() { return !g_work_key.empty() && !g_base.empty() && edit::write(g_work) != g_base; }

void forget_open() {
    g_open_slot = -1;
    g_open_list.clear();
    g_open_entry = -1;
}

// The server's copy is taken when there is none of this page and node, or when nothing of the one held was changed.
void take_document() {
    const EditView& e = g_state.edit;
    const std::string key = std::to_string(static_cast<int>(e.target)) + " " + e.node;
    if (!e.doc.ok || e.target != page_target(g_page)) return;
    if (key != g_work_key || !dirty() || e.doc.written == edit::write(g_work)) {
        if (key != g_work_key) forget_open();
        g_work_key = key;
        g_work = e.doc.programme;
        g_base = e.doc.written;
    }
}

// Asks for what the page shows; "" while no node is chosen or the page changes nothing.
void watch_page() {
    const edit::Target target = page_target(g_page);
    if (g_actions.watch) g_actions.watch(g_node.empty() ? edit::Target::kNone : target, g_node);
}

void changed() {
    ++g_edit_serial;
    redraw_later();
}

// The list the entry editor works on: of the programme, or of the slot being edited.
json::Value* holder_of() {
    if (g_open_slot < 0) return &g_work;
    json::Value& slots = edit::list(g_work, "slots");
    if (static_cast<std::size_t>(g_open_slot) >= slots.items.size()) return nullptr;
    return &slots.items[static_cast<std::size_t>(g_open_slot)];
}

json::Value* slot_at(int index) {
    json::Value& slots = edit::list(g_work, "slots");
    return index >= 0 && static_cast<std::size_t>(index) < slots.items.size() ? &slots.items[static_cast<std::size_t>(index)] : nullptr;
}

json::Value* entry_of() {
    json::Value* holder = g_open_list.empty() ? nullptr : holder_of();
    if (holder == nullptr) return nullptr;
    json::Value& entries = edit::list(*holder, g_open_list);
    return g_open_entry >= 0 && static_cast<std::size_t>(g_open_entry) < entries.items.size() ? &entries.items[static_cast<std::size_t>(g_open_entry)] : nullptr;
}

lv_obj_t* switch_button(lv_obj_t* parent, const std::string& words, bool on, Handler handler) {
    return button(parent, words + ": " + text(on ? T::kOn : T::kOff), on, std::move(handler), kSmall);
}

// A text field of the draft: what is typed is kept as it is typed; `number_field` keeps a number, or nothing that the check would take.
void text_field(lv_obj_t* parent, T name, const std::string& value, int width, std::uint32_t max, std::function<void(const std::string&)> put) {
    field(parent, name, value, width, false, max, [put](const char* v) {
        put(v);
        ++g_edit_serial;
    });
}

std::string number_of(const json::Value& o, const char* name) {
    const json::Value* v = o.get(name);
    return v != nullptr && v->is_number() ? edit::shown(v->number) : "";
}

json::Value number_or_nothing(const std::string& typed) {
    const double v = edit::typed_number(typed);
    return std::isfinite(v) ? edit::number(v) : edit::null();
}

T problem_text(edit::Problem problem) {
    switch (problem) {
        case edit::Problem::kSeconds: return T::kBadSeconds;
        case edit::Problem::kAmount: return T::kBadAmount;
        case edit::Problem::kTime: return T::kBadTime;
        case edit::Problem::kDate: return T::kBadDate;
        case edit::Problem::kName: return T::kBadName;
        case edit::Problem::kPriority: return T::kBadPriority;
        case edit::Problem::kAboveMax: return T::kAboveMax;
        case edit::Problem::kRamp: return T::kBadRamp;
        case edit::Problem::kFrequency: return T::kBadFrequency;
        default: return T::kBadText;
    }
}

// Whether this page may change anything; when not, the reason is written.
bool edit_open(lv_obj_t* panel) {
    if (!connected(panel)) return false;
    const bool wanted = g_page == Page::kRdsEdit ? g_state.settings.edit_rds : g_state.settings.edit_power;
    if (!wanted || !actions_on(g_state)) return note(panel, T::kEditOff), false;
    if (g_state.session != Session::kSignedIn) return note(panel, sign_note()), false;
    if (!edit::role_may_edit(g_state.operator_role)) return note(panel, T::kEditRole), false;
    return true;
}

bool edit_nodes(lv_obj_t* panel) {
    if (!g_state.nodes.ok || g_state.nodes.nodes.empty()) return note(panel, T::kNoNodes), false;
    label(panel, text(T::kChooseNode), kSmall, theme().muted);
    lv_obj_t* list = row(panel, 8);
    bool known = false;
    for (const ListedNode& node : g_state.nodes.nodes) {
        const std::string id = node.id;
        known = known || id == g_node;
        button(list, id, id == g_node, [id] {
            if (dirty()) return;   // send or discard first
            forget_open();
            g_work_key.clear();
            choose_node(id);
            watch_page();
        }, kSmall);
    }
    return known;
}

void send_changes() {
    if (!dirty() || edit::problem_of(g_work, page_target(g_page)) != edit::Problem::kNone || g_state.edit.save == SaveState::kSending) return;
    if (!g_pending.touch("edit", lv_tick_get())) return redraw_later();
    if (g_actions.save_edit) g_actions.save_edit(page_target(g_page), g_node, g_base, edit::write(g_work));
    redraw_later();
}

// What happened to the last sending, what would be refused and the two buttons.
void send_bar(lv_obj_t* panel) {
    const EditView& e = g_state.edit;
    if (e.save == SaveState::kSaved && !dirty()) wrapped(panel, text(T::kSaved), kMedium, theme().good, kContentWidth);
    if (e.save == SaveState::kRefused) wrapped(panel, std::string(text(T::kNotSaved)) + ": " + e.reason, kMedium, theme().bad, kContentWidth);
    if (e.save == SaveState::kChanged) wrapped(panel, text(T::kChangedElsewhere), kMedium, theme().bad, kContentWidth);
    if (e.save == SaveState::kNoAnswer) wrapped(panel, text(T::kNoAnswerSave), kMedium, theme().warning, kContentWidth);
    const edit::Problem problem = edit::problem_of(g_work, page_target(g_page));
    if (problem != edit::Problem::kNone) wrapped(panel, text(problem_text(problem)), kMedium, theme().bad, kContentWidth);
    lv_obj_t* bar = row(panel, 12);
    const bool armed = g_pending.armed("edit", lv_tick_get());
    button(bar, text(armed ? T::kTouchAgain : T::kSendChanges), true, send_changes, kSmall);
    button(bar, text(T::kDiscard), false, [] {
        g_work_key.clear();
        forget_open();
        take_document();
        changed();
    }, kSmall);
    if (dirty()) label(bar, text(T::kUnsent), kSmall, theme().warning);
}

// The names or the RadioTexts of the programme or of a slot, each with its switch, and the button that adds one.
void entry_list(lv_obj_t* parent, const char* name, T heading) {
    json::Value* holder = holder_of();
    if (holder == nullptr) return;
    json::Value& entries = edit::list(*holder, name);
    lv_obj_t* o = card(parent, theme().border);
    card_line(o, text(heading), theme().text, kMedium);
    const std::string list_name = name;
    for (std::size_t i = 0; i < entries.items.size(); ++i) {
        const json::Value& entry = entries.items[i];
        const bool on = entry.bool_or("enabled", false);
        lv_obj_t* line = row(o, 8);
        lv_obj_t* toggle = button(line, on ? LV_SYMBOL_OK : LV_SYMBOL_CLOSE, on, [list_name, i] {
            json::Value* h = holder_of();
            if (h == nullptr) return;
            json::Value& item = edit::list(*h, list_name).items[i];
            edit::set(item, "enabled", edit::boolean(!item.bool_or("enabled", false)));
            changed();
        }, kSmall);
        lv_obj_set_style_text_font(lv_obj_get_child(toggle, 0), &lv_font_montserrat_24, 0);  // the symbols live in this font
        clipped(line, entry.string_or("text", ""), kMedium, on ? theme().text : theme().muted, 420);
        button(line, text(T::kEditEntry), false, [list_name, i] {
            g_open_list = list_name;
            g_open_entry = static_cast<int>(i);
            changed();
        }, kSmall);
        button(line, text(T::kRemove), false, [list_name, i] {
            json::Value* h = holder_of();
            if (h == nullptr) return;
            json::Value& items = edit::list(*h, list_name);
            items.items.erase(items.items.begin() + static_cast<std::ptrdiff_t>(i));
            changed();
        }, kSmall);
    }
    if (entries.items.size() < edit::kMaxList) {
        button(o, text(T::kAdd), false, [list_name] {
            json::Value* h = holder_of();
            if (h == nullptr) return;
            json::Value& items = edit::list(*h, list_name);
            items.items.push_back(list_name == "ps" ? edit::new_name() : edit::new_radiotext());
            g_open_list = list_name;
            g_open_entry = static_cast<int>(items.items.size()) - 1;
            changed();
        }, kSmall);
    }
}

void entry_form(lv_obj_t* panel) {
    json::Value* entry = entry_of();
    if (entry == nullptr) return;
    const bool name = g_open_list == "ps";
    lv_obj_t* o = card(panel, theme().accent);
    card_line(o, text(name ? T::kPartNames : T::kPartRadiotext), theme().text, kMedium);
    text_field(o, T::kTextField, entry->string_or("text", ""), 720, name ? 64 : 128, [](const std::string& v) {
        if (json::Value* e = entry_of()) edit::set(*e, "text", edit::text(v));
    });
    if (name) {
        text_field(o, T::kSecondsField, number_of(*entry, "seconds"), 340, 3, [](const std::string& v) {
            if (json::Value* e = entry_of()) edit::set(*e, "seconds", number_or_nothing(v));
        });
        lv_obj_t* align = row(o, 8);
        const struct { const char* word; T name; } aligns[] = {{"left", T::kAlignLeft}, {"center", T::kAlignCenter}, {"right", T::kAlignRight}};
        for (const auto& a : aligns) {
            const std::string word = a.word;
            button(align, text(a.name), entry->string_or("align", "") == word, [word] {
                if (json::Value* e = entry_of()) edit::set(*e, "align", edit::text(word));
                changed();
            }, kSmall);
        }
    } else {
        lv_obj_t* by = row(o, 8);
        const struct { const char* word; T name; int start; } kinds[] = {{"time", T::kByTime, 30}, {"count", T::kByCount, 3}};
        for (const auto& k : kinds) {
            const std::string word = k.word;
            const int start = k.start;
            button(by, text(k.name), entry->string_or("by", "") == word, [word, start] {
                if (json::Value* e = entry_of()) {
                    if (e->string_or("by", "") != word) edit::set(*e, "amount", edit::number(start));
                    edit::set(*e, "by", edit::text(word));
                }
                changed();
            }, kSmall);
        }
        text_field(o, T::kAmountField, number_of(*entry, "amount"), 720, 4, [](const std::string& v) {
            if (json::Value* e = entry_of()) edit::set(*e, "amount", number_or_nothing(v));
        });
        text_field(o, T::kEveryField, number_of(*entry, "every"), 720, 2, [](const std::string& v) {
            if (json::Value* e = entry_of()) edit::set(*e, "every", number_or_nothing(v));
        });
    }
    button(o, text(T::kDone), true, [] {
        g_open_list.clear();
        g_open_entry = -1;
        changed();
    }, kSmall);
}

// From, to, priority and days: the same for a slot of the RDS and one of the power.
void slot_times(lv_obj_t* o, const json::Value& slot) {
    lv_obj_t* times = row(o);
    const auto put_text = [](const char* key) {
        return [key](const std::string& v) {
            if (json::Value* s = slot_at(g_open_slot)) edit::set(*s, key, edit::text(v));
        };
    };
    text_field(times, T::kFromClock, slot.string_or("from", ""), 230, 5, put_text("from"));
    text_field(times, T::kToClock, slot.string_or("to", ""), 230, 5, put_text("to"));
    text_field(times, T::kPriorityField, number_of(slot, "priority"), 260, 1, [](const std::string& v) {
        if (json::Value* s = slot_at(g_open_slot)) edit::set(*s, "priority", number_or_nothing(v));
    });
    lv_obj_t* dates = row(o);
    const auto put_date = [](const char* key) {
        return [key](const std::string& v) {
            json::Value* s = slot_at(g_open_slot);
            if (s == nullptr) return;
            if (v.empty()) edit::drop(*s, key);
            else edit::set(*s, key, edit::text(v));
        };
    };
    text_field(dates, T::kDateFrom, slot.string_or("date_from", ""), 355, 10, put_date("date_from"));
    text_field(dates, T::kDateTo, slot.string_or("date_to", ""), 355, 10, put_date("date_to"));
    card_line(o, text(T::kDays), theme().muted);
    lv_obj_t* days = row(o, 6);
    static constexpr T kNames[7] = {T::kDayMon, T::kDayTue, T::kDayWed, T::kDayThu, T::kDayFri, T::kDaySat, T::kDaySun};
    for (int i = 0; i < 7; ++i) {
        const int day = (i + 1) % 7;   // the server counts from Sunday
        button(days, text(kNames[i]), edit::has_day(slot, day), [day] {
            if (json::Value* s = slot_at(g_open_slot)) edit::toggle_day(*s, day);
            changed();
        }, kSmall);
    }
}

std::string span_of(const json::Value& slot) {
    std::string out = slot.string_or("from", "") + " - " + slot.string_or("to", "");
    const std::string from = slot.string_or("date_from", ""), to = slot.string_or("date_to", "");
    if (!from.empty() || !to.empty()) out += "   " + from + " / " + to;
    return out;
}

// The slots of either page: what each one says, its switch, edit and remove.
void slot_list(lv_obj_t* panel, bool rds) {
    json::Value& slots = edit::list(g_work, "slots");
    lv_obj_t* o = card(panel, theme().border);
    card_line(o, text(T::kPartSlots), theme().text, kMedium);
    for (std::size_t i = 0; i < slots.items.size(); ++i) {
        const json::Value& slot = slots.items[i];
        const bool on = slot.bool_or("enabled", false);
        lv_obj_t* line = row(o, 8);
        lv_obj_t* toggle = button(line, on ? LV_SYMBOL_OK : LV_SYMBOL_CLOSE, on, [i] {
            if (json::Value* s = slot_at(static_cast<int>(i))) edit::set(*s, "enabled", edit::boolean(!s->bool_or("enabled", false)));
            changed();
        }, kSmall);
        lv_obj_set_style_text_font(lv_obj_get_child(toggle, 0), &lv_font_montserrat_24, 0);  // the symbols live in this font
        clipped(line, (rds ? slot.string_or("name", "") : number_of(slot, "power_w") + " W") + "   " + span_of(slot), kSmall, on ? theme().text : theme().muted, 420);
        button(line, text(T::kEditEntry), false, [i] {
            g_open_slot = static_cast<int>(i);
            changed();
        }, kSmall);
        button(line, text(T::kRemove), false, [i] {
            json::Value& all = edit::list(g_work, "slots");
            all.items.erase(all.items.begin() + static_cast<std::ptrdiff_t>(i));
            changed();
        }, kSmall);
    }
    if (slots.items.size() < (rds ? edit::kMaxRdsSlots : edit::kMaxList)) {
        button(o, text(T::kAdd), false, [rds] {
            json::Value& all = edit::list(g_work, "slots");
            std::string name;
            for (std::size_t n = all.items.size() + 1; rds; ++n) {
                name = "S" + std::to_string(n);
                bool taken = false;
                for (const json::Value& s : all.items) taken = taken || s.string_or("name", "") == name;
                if (!taken) break;
            }
            all.items.push_back(rds ? edit::new_rds_slot(name) : edit::new_power_slot());
            g_open_slot = static_cast<int>(all.items.size()) - 1;
            changed();
        }, kSmall);
    }
}

void slot_form(lv_obj_t* panel, bool rds) {
    json::Value* slot = slot_at(g_open_slot);
    if (slot == nullptr) return;
    lv_obj_t* o = card(panel, theme().accent);
    card_line(o, text(T::kPartSlots), theme().text, kMedium);
    if (rds) {
        text_field(o, T::kSlotName, slot->string_or("name", ""), 500, 32, [](const std::string& v) {
            if (json::Value* s = slot_at(g_open_slot)) edit::set(*s, "name", edit::text(v));
        });
    } else {
        text_field(o, T::kWatts, number_of(*slot, "power_w"), 340, 9, [](const std::string& v) {
            if (json::Value* s = slot_at(g_open_slot)) edit::set(*s, "power_w", number_or_nothing(v));
        });
    }
    slot_times(o, *slot);
    button(o, text(T::kDone), true, [] {
        g_open_slot = -1;
        changed();
    }, kSmall);
    if (rds) {
        entry_list(panel, "ps", T::kPartNames);
        entry_list(panel, "radiotext", T::kPartRadiotext);
    }
}

// The choice by hand: for some hours from the time of the server, or released.
void hand_buttons(lv_obj_t* parent, std::function<void(std::int64_t)> choose) {
    if (g_state.edit.server_now_ms <= 0) {
        card_line(parent, text(T::kNoServerClock), theme().warning);
        return;
    }
    lv_obj_t* line = row(parent, 8);
    const struct { T name; int hours; } spans[] = {{T::kHour1, 1}, {T::kHour4, 4}, {T::kHour24, 24}};
    for (const auto& s : spans) {
        const int hours = s.hours;
        button(line, text(s.name), false, [choose, hours] {
            choose(g_state.edit.server_now_ms + static_cast<std::int64_t>(hours) * 3600000);
            changed();
        }, kSmall);
    }
}

void release_button(lv_obj_t* parent) {
    button(parent, text(T::kRelease), false, [] {
        edit::set(g_work, "override", edit::null());
        changed();
    }, kSmall);
}

void rds_edit_body(lv_obj_t* panel) {
    if (!g_open_list.empty()) return entry_form(panel);
    if (g_open_slot >= 0) return slot_form(panel, true);
    const edit::Doc& doc = g_state.edit.doc;
    // basic: the switch and the texts; intermediate: also the parts and the frequency; advanced and up: also sources, messages and the timetable
    const int profile = g_state.settings.rds_profile;
    send_bar(panel);
    lv_obj_t* master = card(panel, theme().border);
    switch_button(master, text(T::kLiveTexts), g_work.bool_or("enabled", false), [] {
        edit::set(g_work, "enabled", edit::boolean(!g_work.bool_or("enabled", false)));
        changed();
    });
    lv_obj_t* parts = row(master, 8);
    static constexpr struct { const char* word; T name; } kParts[] = {
        {"ps", T::kPartNames},          {"radiotext", T::kPartRadiotext}, {"sources", T::kPartSources}, {"interrupts", T::kPartMessages},
        {"slots", T::kPartSlots},       {"replace", T::kPartReplace},     {"clock", T::kPartClock},     {"frequency", T::kPartFrequency}};
    for (const auto& part : kParts) {
        if (profile == 0) break;
        const std::string word = part.word;
        switch_button(parts, text(part.name), !edit::has_word(g_work, "off", word), [word] {
            edit::toggle_word(g_work, "off", word);
            changed();
        });
    }
    if (!doc.ps.empty() || !doc.radiotext.empty()) {
        lv_obj_t* now = card(panel, theme().good);
        card_line(now, text(T::kComposedNow), theme().muted);
        if (!doc.ps.empty()) card_line(now, doc.ps, theme().text, kMedium);
        if (!doc.radiotext.empty()) card_line(now, doc.radiotext, theme().text);
    }
    entry_list(panel, "ps", T::kPartNames);
    entry_list(panel, "radiotext", T::kPartRadiotext);
    const char* const switched[] = {"sources", "interrupts"};
    for (const char* name : switched) {
        json::Value& entries = edit::list(g_work, name);
        if (entries.items.empty() || profile < 2) continue;
        const bool sources = std::string(name) == "sources";
        lv_obj_t* o = card(panel, theme().border);
        card_line(o, text(sources ? T::kPartSources : T::kPartMessages), theme().text, kMedium);
        lv_obj_t* line = row(o, 8);
        for (std::size_t i = 0; i < entries.items.size(); ++i) {
            const json::Value& entry = entries.items[i];
            const std::string words = sources ? entry.string_or("id", "") + " (" + entry.string_or("type", "") + ")"
                                              : entry.string_or("from", "") + " " + entry.string_or("ps", entry.string_or("radiotext", "")).substr(0, 20);
            const std::string list_name = name;
            switch_button(line, words, entry.bool_or("enabled", false), [list_name, i] {
                json::Value& item = edit::list(g_work, list_name).items[i];
                edit::set(item, "enabled", edit::boolean(!item.bool_or("enabled", false)));
                changed();
            });
        }
    }
    if (profile >= 2) slot_list(panel, true);
    json::Value& slots = edit::list(g_work, "slots");
    if (profile >= 2 && !slots.items.empty()) {
        lv_obj_t* o = card(panel, theme().border);
        card_line(o, std::string(text(T::kRulingSlot)) + ": " + (doc.slot.empty() ? std::string(text(T::kDefaultContent)) : doc.slot), theme().text);
        const json::Value* held = g_work.get("override");
        const std::string by_hand = held != nullptr && held->is_object() ? held->string_or("slot", "") : "";
        const bool holding = held != nullptr && held->is_object();
        if (holding) card_line(o, std::string(text(T::kByHand)) + ": " + (by_hand.empty() ? std::string(text(T::kDefaultContent)) : by_hand) + "   " +
                                      utc(held->number_or("until_ms", 0)), theme().warning);
        for (std::size_t i = 0; i <= slots.items.size(); ++i) {
            const std::string name = i == slots.items.size() ? "" : slots.items[i].string_or("name", "");
            if (i < slots.items.size() && !slots.items[i].bool_or("enabled", false)) continue;
            card_line(o, name.empty() ? std::string(text(T::kDefaultContent)) : name, theme().muted);
            hand_buttons(o, [name](std::int64_t until) {
                json::Value choice = edit::object();
                edit::set(choice, "slot", edit::text(name));
                edit::set(choice, "until_ms", edit::number(static_cast<double>(until)));
                edit::set(g_work, "override", std::move(choice));
            });
        }
        if (holding) release_button(o);
    }
    if (profile == 0) return;
    lv_obj_t* other = card(panel, theme().border);
    text_field(other, T::kFrequencyField, number_of(g_work, "frequency_mhz"), 500, 6, [](const std::string& v) {
        edit::set(g_work, "frequency_mhz", number_or_nothing(v));
    });
}

void power_edit_body(lv_obj_t* panel) {
    if (g_open_slot >= 0) return slot_form(panel, false);
    const edit::Doc& doc = g_state.edit.doc;
    send_bar(panel);
    lv_obj_t* master = card(panel, theme().border);
    switch_button(master, text(T::kTimetable), g_work.bool_or("enabled", false), [] {
        edit::set(g_work, "enabled", edit::boolean(!g_work.bool_or("enabled", false)));
        changed();
    });
    if (doc.has_level) card_line(master, std::string(text(T::kPowerNow)) + ": " + edit::shown(doc.level_w) + " W", theme().text, kMedium);
    if (!doc.clock_ok) card_line(master, text(T::kNoServerClock), theme().warning);
    const auto put = [](const char* key) {
        return [key](const std::string& v) { edit::set(g_work, key, number_or_nothing(v)); };
    };
    lv_obj_t* values = card(panel, theme().border);
    text_field(values, T::kMaxWatts, number_of(g_work, "max_w"), 500, 9, put("max_w"));
    text_field(values, T::kDefaultWatts, number_of(g_work, "default_w"), 500, 9, put("default_w"));
    text_field(values, T::kRampField, number_of(g_work, "ramp_s"), 500, 3, put("ramp_s"));
    slot_list(panel, false);
    lv_obj_t* o = card(panel, theme().border);
    card_line(o, text(T::kByHand), theme().text, kMedium);
    const json::Value* held = g_work.get("override");
    const bool holding = held != nullptr && held->is_object();
    if (holding) card_line(o, number_of(*held, "power_w") + " W   " + utc(held->number_or("until_ms", 0)), theme().warning);
    field(o, T::kWatts, g_hand_watts, 340, false, 9, [](const char* v) { g_hand_watts = v; });
    hand_buttons(o, [](std::int64_t until) {
        const double watts = edit::typed_number(g_hand_watts);
        if (!std::isfinite(watts)) return;
        json::Value choice = edit::object();
        edit::set(choice, "power_w", edit::number(watts));
        edit::set(choice, "until_ms", edit::number(static_cast<double>(until)));
        edit::set(g_work, "override", std::move(choice));   // above the maximum, the check says so and nothing is sent
    });
    if (holding) release_button(o);
}

void edit_page(lv_obj_t* panel) {
    const bool rds = g_page == Page::kRdsEdit;
    title(panel, rds ? T::kEditLive : T::kPowerPlan);
    note(panel, rds ? T::kRdsSendNote : T::kPowerSimNote);
    if (rds) rds_profile_row(panel);
    if (!edit_open(panel) || !edit_nodes(panel)) return;
    if (rds) station_card(panel);
    const std::string key = std::to_string(static_cast<int>(page_target(g_page))) + " " + g_node;
    if (key != g_work_key) {
        note(panel, g_state.edit.too_large && g_state.edit.node == g_node ? T::kNotEditable : T::kReading);
        return;
    }
    if (rds) rds_edit_body(panel);
    else power_edit_body(panel);
    if (rds) rds2_card(panel);
}

// What the pages of this file are drawn from.
std::string edit_print() {
    const EditView& e = g_state.edit;
    return std::to_string(g_edit_serial) + " " + std::to_string(static_cast<int>(e.save)) + e.reason + e.doc.written + e.doc.slot + e.doc.ps + e.doc.radiotext +
           edit::shown(e.doc.level_w) + (e.too_large ? "L" : "") + (e.server_now_ms > 0 ? "c" : "") + g_work_key +
           (g_state.station.loaded ? g_state.station.node + g_state.station.text : std::string()) + std::to_string(static_cast<int>(g_state.notice));
}
