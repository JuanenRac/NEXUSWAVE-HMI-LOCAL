// NEXUSWAVE-HMI-LOCAL - the start screen: the logo of main/splash/logo.svg as layers, moved with the times of its drawing.
// Part of ui.cpp. The layers are cut by tools/make_splash.py; the places below are the ones written there.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

enum Layer { kBg, kAura, kWave1, kWave2, kOrbit, kEmblem, kArc1, kArc2, kArc3, kFm1, kFm2, kFm3, kFm4, kRds, kShimmer, kLayers };

struct Place {
    int x, y;
};
constexpr Place kPlace[kLayers] = {{0, 0},     {224, 64},  {0, 216},   {0, 216},   {312, 72},  {312, 72},  {632, 64}, {664, 40},
                                   {696, 16},  {252, 436}, {252, 436}, {252, 436}, {252, 436}, {370, 439}, {0, 310}};

struct Dot {
    float x, y, r, delay;
};
constexpr Dot kDots[] = {{614.4F, 126.4F, 4.4F, 0.0F}, {654.4F, 169.6F, 5.6F, 0.7F}, {595.2F, 172.8F, 6.0F, 1.4F},
                         {630.4F, 222.4F, 6.8F, 0.0F}, {574.4F, 252.8F, 4.0F, 0.7F}};
constexpr int kShimmerX = 160, kShimmerY = 310, kShimmerWidth = 677, kShimmerHeight = 66;

struct Stage {
    lv_draw_buf_t* art[kLayers] = {};
    lv_obj_t* aura = nullptr;
    lv_obj_t* wave1[2] = {};
    lv_obj_t* wave2[2] = {};
    lv_obj_t* orbit = nullptr;
    lv_obj_t* dot[5] = {};
    lv_obj_t* arc[3] = {};
    lv_obj_t* fm[4] = {};
    lv_obj_t* rds = nullptr;
    lv_obj_t* shimmer = nullptr;
    lv_obj_t* bar = nullptr;
    lv_obj_t* words = nullptr;
    lv_timer_t* timer = nullptr;
    std::uint32_t from = 0;
};
Stage g_start;

void free_art() {
    for (auto*& art : g_start.art) {
        if (art != nullptr) lv_draw_buf_destroy(art);
        art = nullptr;
    }
}

// A PNG of the firmware as pixels in memory; nothing if it cannot be read.
lv_draw_buf_t* unpack(const nw_art& art) {
    lv_image_dsc_t source{};
    source.header.magic = LV_IMAGE_HEADER_MAGIC;
    source.header.cf = LV_COLOR_FORMAT_RAW_ALPHA;
    source.data = art.data;
    source.data_size = art.size;
    lv_image_decoder_dsc_t decoder{};
    if (lv_image_decoder_open(&decoder, &source, nullptr) != LV_RESULT_OK) return nullptr;
    lv_draw_buf_t* out = decoder.decoded == nullptr ? nullptr : lv_draw_buf_dup(decoder.decoded);
    lv_image_decoder_close(&decoder);
    return out;
}

// The background covers the whole screen and never changes: kept in the colours of the screen, with a fine pattern against bands.
lv_draw_buf_t* flatten(lv_draw_buf_t* from) {
    if (from == nullptr || from->header.cf != LV_COLOR_FORMAT_ARGB8888) return from;
    lv_draw_buf_t* to = lv_draw_buf_create(from->header.w, from->header.h, LV_COLOR_FORMAT_RGB565, 0);
    if (to == nullptr) return from;
    static constexpr int kPattern[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for (std::uint32_t y = 0; y < from->header.h; ++y) {
        const auto* in = reinterpret_cast<const lv_color32_t*>(from->data + y * from->header.stride);
        auto* out = reinterpret_cast<std::uint16_t*>(to->data + y * to->header.stride);
        for (std::uint32_t x = 0; x < from->header.w; ++x) {
            const int add = kPattern[y & 3][x & 3];
            const int red = std::min(255, in[x].red + add / 2);
            const int green = std::min(255, in[x].green + add / 4);
            const int blue = std::min(255, in[x].blue + add / 2);
            out[x] = static_cast<std::uint16_t>(((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3));
        }
    }
    lv_draw_buf_destroy(from);
    return to;
}

lv_obj_t* layer(lv_obj_t* parent, Layer which, int x, int y) {
    lv_obj_t* o = lv_image_create(parent);
    if (g_start.art[which] != nullptr) lv_image_set_src(o, g_start.art[which]);
    lv_obj_set_pos(o, x, y);
    return o;
}

lv_obj_t* layer(lv_obj_t* parent, Layer which) { return layer(parent, which, kPlace[which].x, kPlace[which].y); }

// The easing curve of the drawing: the value at the time t (0..1) of the curve with these two control points.
float eased(float t, float x1, float y1, float x2, float y2) {
    float low = 0, high = 1, at = t;
    for (int i = 0; i < 18; ++i) {
        at = (low + high) / 2;
        const float x = 3 * (1 - at) * (1 - at) * at * x1 + 3 * (1 - at) * at * at * x2 + at * at * at;
        if (x < t) low = at;
        else high = at;
    }
    return 3 * (1 - at) * (1 - at) * at * y1 + 3 * (1 - at) * at * at * y2 + at * at * at;
}

// Where a cycle of `period` seconds that started `delay` seconds late is: 0..1, or negative before it started.
float cycle(float now, float period, float delay = 0) { return now < delay ? -1.0F : std::fmod(now - delay, period) / period; }

// Goes from 0 to 1 and back in one cycle, eased at both halves.
float breath(float at) {
    if (at < 0) return 0;
    return eased(at < 0.5F ? at * 2 : 2 - at * 2, 0.42F, 0.0F, 0.58F, 1.0F);
}

lv_opa_t opacity(float part) { return static_cast<lv_opa_t>(std::max(0.0F, std::min(1.0F, part)) * 255.0F + 0.5F); }

void move_stage(float now) {
    lv_obj_set_style_image_opa(g_start.aura, opacity(0.72F + 0.24F * breath(cycle(now, 4.5F))), 0);
    const float left = cycle(now, 15.0F), right = cycle(now, 19.0F);
    const int first = -static_cast<int>(left * kWidth), second = static_cast<int>(right * kWidth) - kWidth;
    const int up = static_cast<int>(std::lround(-3.2F * (left < 0.5F ? left * 2 : 2 - left * 2)));
    const int down = static_cast<int>(std::lround(3.2F * (right < 0.5F ? right * 2 : 2 - right * 2)));
    for (int i = 0; i < 2; ++i) {
        lv_obj_set_pos(g_start.wave1[i], first + i * kWidth, kPlace[kWave1].y + up);
        lv_obj_set_pos(g_start.wave2[i], second + i * kWidth, kPlace[kWave2].y + down);
    }
    lv_obj_set_style_image_opa(g_start.orbit, opacity(0.30F + 0.60F * breath(cycle(now, 3.5F))), 0);
    for (int i = 0; i < 5; ++i) lv_obj_set_style_bg_opa(g_start.dot[i], opacity(0.40F * breath(cycle(now, 2.6F, kDots[i].delay))), 0);

    // the three arcs of the radio wave leave the emblem one after another
    for (int i = 0; i < 3; ++i) {
        const float at = cycle(now, 2.8F, 0.9F * static_cast<float>(i));
        lv_obj_t* o = g_start.arc[i];
        if (at < 0 || g_start.art[kArc1 + i] == nullptr) {
            lv_obj_set_style_image_opa(o, LV_OPA_TRANSP, 0);
            continue;
        }
        const float gone = eased(at, 0.16F, 1.0F, 0.3F, 1.0F);
        float seen = 0;
        if (at < 0.18F) seen = 0.95F * eased(at / 0.18F, 0.16F, 1.0F, 0.3F, 1.0F);
        else if (at < 0.85F) seen = 0.95F - 0.10F * eased((at - 0.18F) / 0.67F, 0.16F, 1.0F, 0.3F, 1.0F);
        else seen = 0.85F * (1 - eased((at - 0.85F) / 0.15F, 0.16F, 1.0F, 0.3F, 1.0F));
        const float grown = 0.96F + 0.12F * gone, dx = (-8.0F + 20.0F * gone) * 0.8F, dy = (4.0F - 10.0F * gone) * 0.8F;
        const float half_w = static_cast<float>(g_start.art[kArc1 + i]->header.w) / 2;
        const float half_h = static_cast<float>(g_start.art[kArc1 + i]->header.h) / 2;
        const float x = 596 + grown * (static_cast<float>(kPlace[kArc1 + i].x) + half_w + dx - 596);
        const float y = 152 + grown * (static_cast<float>(kPlace[kArc1 + i].y) + half_h + dy - 152);
        lv_image_set_scale(o, static_cast<std::uint32_t>(grown * 256));
        lv_obj_set_pos(o, static_cast<int>(std::lround(x - half_w)), static_cast<int>(std::lround(y - half_h)));
        lv_obj_set_style_image_opa(o, opacity(seen), 0);
    }
    for (int i = 0; i < 4; ++i) {
        lv_obj_set_style_image_opa(g_start.fm[i], opacity(0.45F + 0.55F * breath(cycle(now, 1.8F, 0.25F * static_cast<float>(i)))), 0);
    }
    lv_image_set_rotation(g_start.rds, static_cast<std::int32_t>(cycle(now, 9.0F) * 3600));
    const float over = -240.0F + 1360.0F * cycle(now, 3.6F);
    lv_obj_set_x(g_start.shimmer, static_cast<int>(std::lround((over - 190) * 0.8F)) - kShimmerX);
}

void stage_tick(lv_timer_t*) { move_stage(static_cast<float>(lv_tick_elaps(g_start.from)) / 1000.0F); }

// Builds the layers on the start screen, from the back to the front.
void build_stage(lv_obj_t* screen) {
    static const nw_art* const kArt[kLayers] = {&nw_art_bg,  &nw_art_aura, &nw_art_wave1, &nw_art_wave2, &nw_art_orbit,
                                                &nw_art_emblem, &nw_art_arc1, &nw_art_arc2, &nw_art_arc3, &nw_art_fm1,
                                                &nw_art_fm2, &nw_art_fm3, &nw_art_fm4, &nw_art_rds, &nw_art_shimmer};
    free_art();
    for (int i = 0; i < kLayers; ++i) g_start.art[i] = unpack(*kArt[i]);
    g_start.art[kBg] = flatten(g_start.art[kBg]);
    layer(screen, kBg);
    g_start.aura = layer(screen, kAura);
    for (int i = 0; i < 2; ++i) g_start.wave1[i] = layer(screen, kWave1);
    for (int i = 0; i < 2; ++i) g_start.wave2[i] = layer(screen, kWave2);
    g_start.orbit = layer(screen, kOrbit);
    layer(screen, kEmblem);
    for (int i = 0; i < 5; ++i) {
        const int across = static_cast<int>(std::lround(kDots[i].r * 2));
        lv_obj_t* o = plain(screen);
        lv_obj_set_size(o, across, across);
        lv_obj_set_pos(o, static_cast<int>(std::lround(kDots[i].x - kDots[i].r)), static_cast<int>(std::lround(kDots[i].y - kDots[i].r)));
        lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(o, color(0xFFFFFF), 0);
        g_start.dot[i] = o;
    }
    for (int i = 0; i < 3; ++i) g_start.arc[i] = layer(screen, static_cast<Layer>(kArc1 + i));
    for (int i = 0; i < 4; ++i) g_start.fm[i] = layer(screen, static_cast<Layer>(kFm1 + i));
    g_start.rds = layer(screen, kRds);
    lv_image_set_pivot(g_start.rds, 24, 23);
    lv_obj_t* glass = plain(screen);   // the shine passes over the name only
    lv_obj_set_size(glass, kShimmerWidth, kShimmerHeight);
    lv_obj_set_pos(glass, kShimmerX, kShimmerY);
    lv_obj_remove_flag(glass, LV_OBJ_FLAG_SCROLLABLE);
    g_start.shimmer = layer(glass, kShimmer, 0, 0);
    g_start.from = lv_tick_get();
    move_stage(0);
    g_start.timer = lv_timer_create(stage_tick, 33, nullptr);
}

void end_stage() {
    if (g_start.timer != nullptr) lv_timer_delete(g_start.timer);
    g_start.timer = nullptr;
    // the pictures are freed here: the layers go with the screen right after, and nothing is drawn in between
    free_art();
}
