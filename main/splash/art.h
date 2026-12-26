// The pictures of the start screen, kept in the firmware as PNG (tools/embed_splash.py).
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const unsigned char* data;
    unsigned int size;
} nw_art;

extern const nw_art nw_art_bg, nw_art_aura, nw_art_wave1, nw_art_wave2, nw_art_orbit, nw_art_emblem, nw_art_arc1, nw_art_arc2, nw_art_arc3,
    nw_art_fm1, nw_art_fm2, nw_art_fm3, nw_art_fm4, nw_art_rds, nw_art_shimmer;

#ifdef __cplusplus
}
#endif
