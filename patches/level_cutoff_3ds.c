// The Level cut-off row: for speed, what is farther ahead of the camera than
// it isn't drawn, the world fading into what is behind it before that
// (rt64-3ds's gEX3DSFog), so nothing is seen to go. Banjo-Kazooie's and
// Banjo-Tooie's ports have the same row; DK64's levels are smaller, with far
// planes of 900 to 3500 (DK Isles 8000), so its useful distances are shorter.
//
// The level is drawn by the chunk, and a chunk in one of two ways:
// - In boxes (chunk->visible 2), each with bounds the game tests against the
//   view (func_global_asm_8062DBDC): one past the cut-off fails that test
//   (patches_main.c), so its vertices aren't lit and copied either.
// - Whole (the open middles of Jungle Japes and Angry Aztec), as a list of
//   lists: each piece begins with the eight corners of its bounds and a
//   gSPCullDisplayList. The pieces past the cut-off are left out here
//   (func_global_asm_80656B98), before the renderer reads anything of them.
//   (An earlier World distance row dropped their triangles after the vertices
//   were transformed and lit, which saved nothing.)
// Actors and props past it do all their work but the drawing of the model
// (patches_draw.c, patches_matrix.c): the game's logic reads whether an actor
// was drawn, and where its bones are.
#ifdef DK64_3DS
#include "common_structs.h"
#include "patches_main.h"
#include "patch_helpers.h"
#include "rt64_3ds_gbi.h"

DECLARE_FUNC(s32, recomp_get_level_cutoff);

#define FADE_START 0.55f        // of the cut-off, as in the Banjo ports
#define FADE_END 0.95f
#define OBJECT_REACH 300.0f     // an object's origin may be this far past the cut-off with some of it nearer

typedef struct {
    u8 unk0[5];
    u8 visible;
    u8 unk6[0x2C - 0x6];
    s32 lists[4];
    u8 unk3C[0x4C - 0x3C];
    u8 *boxes;          // CutoffBoxLists
    s32 box_count;
    u8 unk54[0x58 - 0x54];
    u8 *verts;          // segment 6
    u8 unk5C[0x1C8 - 0x5C];
} CutoffChunk;

typedef struct {
    s16 box;
    u8 shown;           // a bit a list
    u8 unk3;
    s32 lists[4];
    s32 verts[4];
} CutoffBoxLists;

typedef struct {
    s16 chunk;
    s16 box;
    s16 parent;
    u8 unk6[0x18 - 0x6];
    u8 in_view;
    u8 unk19[3];
} CutoffBox;

typedef struct {
    u32 w0;
    u32 w1;
} Command;

extern f32 D_global_asm_807F5E50[];     // the plane through the eye, facing the view's target: a, b, c, d, not normalized
extern CutoffChunk *chunk_array_pointer;
extern s32 D_global_asm_807F6C28;       // the map's chunks, 0 in the maps that have none
extern CutoffBox *D_global_asm_807F70B0;
extern u8 *D_global_asm_807F5DEC;       // segment 7: the map's lists
extern s16 *D_global_asm_807F7074;      // the matrix the level is drawn with, a scale of a third
extern s32 D_global_asm_8076A0A4;
extern int gameIsInAdventureMode(void);
extern int gameIsInDKTVMode(void);

static u32 s_step = 0xFFFFFFFF;
static f32 s_plane[4];
static f32 s_ahead[4];          // the plane normalized: a point's distance ahead of the eye
static f32 s_cutoff = 0.0f;     // 0 none

static s32 boss_map(void) {
    switch ((s32)current_map) {
        case MAP_JAPES_ARMY_DILLO:
        case MAP_AZTEC_DOGADON:
        case MAP_FACTORY_MAD_JACK:
        case MAP_GALLEON_PUFFTOSS:
        case MAP_FUNGI_DOGADON:
        case MAP_CAVES_ARMY_DILLO:
        case MAP_CASTLE_KING_KUT_OUT:
        case MAP_KROOL_FIGHT_DK_PHASE:
        case MAP_KROOL_FIGHT_DIDDY_PHASE:
        case MAP_KROOL_FIGHT_LANKY_PHASE:
        case MAP_KROOL_FIGHT_TINY_PHASE:
        case MAP_KROOL_FIGHT_CHUNKY_PHASE:
        case MAP_KROOLS_SHOE:
        case MAP_KROOLS_ARENA:
            return TRUE;
    }
    return FALSE;
}

// The whole view stays in cutscenes, in the boss fights, whose bosses attack
// from across the arena, through a scope (a narrower view), in multiplayer
// and in the DK TV demos.
static s32 cutoff_applies(void) {
    return cc_number_of_players < 2 && is_cutscene_active == 0 && D_global_asm_807F6C28 > 0 && character_change_array[0].fov_y >= 45.0f &&
        gameIsInAdventureMode() && !gameIsInDKTVMode() && !boss_map();
}

// The step's cut-off, 0 for none. The camera's plane is set before the first
// chunk is tested; anything asking earlier in the step has the last one's.
static f32 cutoff_now(void) {
    const f32 *p = D_global_asm_807F5E50;
    f32 len;
    s32 i;

    if (s_step == object_timer && s_plane[0] == p[0] && s_plane[1] == p[1] && s_plane[2] == p[2] && s_plane[3] == p[3]) {
        return s_cutoff;
    }
    s_step = object_timer;
    for (i = 0; i < 4; i++) {
        s_plane[i] = p[i];
    }
    s_cutoff = cutoff_applies() ? (f32)recomp_get_level_cutoff() : 0.0f;
    len = _sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    if (len < 1e-3f) {
        s_cutoff = 0.0f;
        return 0.0f;
    }
    for (i = 0; i < 4; i++) {
        s_ahead[i] = p[i] / len;
    }
    return s_cutoff;
}

// Whether a box of the level lies wholly past the cut-off, along the view as
// the fade counts distance (the projection's w).
s32 dk64_3ds_box_past_cutoff(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1) {
    f32 cutoff = cutoff_now();
    f32 a, b;
    f32 ahead;

    if (cutoff <= 0.0f) {
        return FALSE;
    }
    // (A box's corners come in either order: an empty one's are swapped.)
    ahead = s_ahead[3];
    a = s_ahead[0] * x0; b = s_ahead[0] * x1; ahead += (a < b) ? a : b;
    a = s_ahead[1] * y0; b = s_ahead[1] * y1; ahead += (a < b) ? a : b;
    a = s_ahead[2] * z0; b = s_ahead[2] * z1; ahead += (a < b) ? a : b;
    return ahead > cutoff;
}

s32 dk64_3ds_object_past_cutoff(f32 x, f32 y, f32 z) {
    f32 cutoff = cutoff_now();

    return cutoff > 0.0f && s_ahead[0] * x + s_ahead[1] * y + s_ahead[2] * z + s_ahead[3] > cutoff + OBJECT_REACH;
}

// At the head of the level's lists: the frame's fade.
Gfx *dk64_3ds_cutoff_fade(Gfx *dl) {
    f32 cutoff = cutoff_now();

    if (cutoff > 0.0f) {
        gEX3DSFog(dl, (u32)(cutoff * FADE_START), (u32)(cutoff * FADE_END));
        dl += 2;
    }
    return dl;
}

// A piece's list begins with its bounds: gSPVertex(8 corners), gSPCullDisplayList(0, 7).
static s32 piece_past_cutoff(const Command *list, const u8 *verts, f32 scale) {
    const s16 *v;
    s32 i;

    if (list[0].w0 != 0x01008010 || (list[0].w1 >> 24) != 6 || list[1].w0 != 0x03000000 || list[1].w1 != 0xE) {
        return FALSE;
    }
    v = (const s16 *)(verts + (list[0].w1 & 0xFFFFFF));
    for (i = 0; i < 8; i++, v += 8) {
        if ((s_ahead[0] * v[0] + s_ahead[1] * v[1] + s_ahead[2] * v[2]) * scale + s_ahead[3] <= s_cutoff) {
            return FALSE;
        }
    }
    return TRUE;
}

// A list of pieces, without those past the cut-off. FALSE for one holding
// anything but calls (and its own bounds, which end it): not one of pieces.
static s32 emit_pieces(Gfx **dl, const Command *list, const u8 *verts, f32 scale, s32 *cut, s32 depth) {
    const Command *piece;

    for (; (list->w0 >> 24) != 0xDF; list++) {
        if (list->w0 == 0xDE000000 && (list->w1 >> 24) == 7) {
            piece = (const Command *)(D_global_asm_807F5DEC + (list->w1 & 0xFFFFFF));
            if (piece->w0 == 0xDE000000 && depth < 4) {
                if (!emit_pieces(dl, piece, verts, scale, cut, depth + 1)) {
                    return FALSE;
                }
            } else if (piece_past_cutoff(piece, verts, scale)) {
                (*cut)++;
            } else {
                gSPDisplayList((*dl)++, list->w1);
            }
        } else if ((list->w0 >> 24) != 0x01 && (list->w0 >> 24) != 0x03) {
            return FALSE;
        }
    }
    return TRUE;
}

// A chunk's level geometry, one of its four lists.
RECOMP_PATCH Gfx *func_global_asm_80656B98(Gfx *dl, s32 chunk_index, s32 kind) {
    CutoffChunk *chunk = &chunk_array_pointer[(s16)chunk_index];
    s32 list;
    s32 i;

    kind &= 0xFF;
    gDPPipeSync(dl++);
    if (kind > 3) {
        return dl;
    }
    if (chunk->visible != 2) {
        list = chunk->lists[kind];
        // @recomp 3DS: the pieces past the cut-off left out.
        if (cutoff_now() > 0.0f) {
            const Command *commands = (const Command *)PHYS_TO_K0(osVirtualToPhysical((void *)list));
            f32 scale = (f32)(((s32)D_global_asm_807F7074[0] << 16) | (u16)D_global_asm_807F7074[16]) / 65536.0f;
            Gfx *start = dl;
            s32 cut = 0;
            if (piece_past_cutoff(commands, chunk->verts, scale)) {
                return dl;
            }
            if (emit_pieces(&dl, commands, chunk->verts, scale, &cut, 0) && cut > 0) {
                return dl;
            }
            dl = start;
        }
        gSPDisplayList(dl++, osVirtualToPhysical((void *)list));
        return dl;
    }
    for (i = 0; i < chunk->box_count; i++) {
        CutoffBoxLists *lists = &((CutoffBoxLists *)chunk->boxes)[i];
        CutoffBox *box = D_global_asm_807F70B0;
        if (lists->lists[kind] == -1) {
            continue;
        }
        while (box->box != lists->box) {
            box++;
        }
        if (!box->in_view || !(lists->shown & (1 << kind))) {
            continue;
        }
        gSPSegment(dl++, 0x06, osVirtualToPhysical((void *)lists->verts[kind]));
        gDPPipeSync(dl++);
        gSPDisplayList(dl++, osVirtualToPhysical((void *)lists->lists[kind]));
        gDPPipeSync(dl++);
    }
    return dl;
}
#endif
