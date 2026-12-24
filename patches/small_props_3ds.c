// Draw distance's limit for small props: raised, it keeps every prop in view
// out to 5000 units, and most of what that adds is a few pixels across at a
// draw each. A prop is drawn only as far as where it is still SMALLEST_PIXELS
// across, and never nearer than the game's own distance. On a New 3DS at 100%,
// 22 heavy views went from 44 to 54 fps with 12 pixels (59.6 at the game's own
// distances); 20 pixels gave 56, and left out palms that could be seen to go.
#ifdef DK64_3DS
#include "common_structs.h"

#define SMALLEST_PIXELS 12.0f
#define SCREEN_SCALE 290.0f     // pixels across at a distance of 1: 240 lines at the game's 45 degrees
#define PROP_TYPES 0x2C0

extern Prop *D_global_asm_807F6000;
s32 func_global_asm_80659470(s32 arg0);

static u16 s_prop_size[PROP_TYPES];     // the largest side of its model; 0: not measured yet

// How far to draw something this size: `extended` is Draw distance's, `own` the game's.
f32 dk64_3ds_sized_distance(f32 own, f32 extended, f32 size) {
    f32 limit;

    if (extended <= own || size <= 0.0f) {
        return extended;
    }
    limit = size * (SCREEN_SCALE / SMALLEST_PIXELS);
    if (limit >= extended) {
        return extended;
    }
    return limit > own ? limit : own;
}

// The largest side of a prop's model, from its file's vertices. 0 if it can't be told.
static f32 prop_size(s32 type, s16 id) {
    const u8 *file;
    const s16 *v, *end;
    s32 lo[3], hi[3], i, most = 0;

    if (type <= 0 || type >= PROP_TYPES) {
        return 0.0f;
    }
    if (s_prop_size[type] != 0) {
        return (f32)s_prop_size[type];
    }
    if (id == -1) {
        return 0.0f;
    }
    file = (const u8 *)D_global_asm_807F6000[(s16)func_global_asm_80659470(id)].unk24;
    if (file == NULL || file[0x1C] != 1) {      // 1: a model
        return 0.0f;
    }
    v = (const s16 *)(file + *(const s32 *)(file + 0x48));
    end = (const s16 *)(file + *(const s32 *)(file + 0x4C));
    if (v >= end) {
        return 0.0f;
    }
    for (i = 0; i < 3; i++) {
        lo[i] = hi[i] = v[i];
    }
    for (; v < end; v += sizeof(Vtx) / sizeof(s16)) {
        for (i = 0; i < 3; i++) {
            if (v[i] < lo[i]) lo[i] = v[i];
            if (v[i] > hi[i]) hi[i] = v[i];
        }
    }
    for (i = 0; i < 3; i++) {
        if (hi[i] - lo[i] > most) most = hi[i] - lo[i];
    }
    s_prop_size[type] = most < 1 ? 1 : most > 0xFFFF ? 0xFFFF : most;
    return (f32)s_prop_size[type];
}

f32 dk64_3ds_prop_distance(f32 own, f32 extended, s32 type, s16 id, f32 scale) {
    if (extended <= own) {
        return extended;
    }
    return dk64_3ds_sized_distance(own, extended, prop_size(type, id) * scale);
}
#endif
