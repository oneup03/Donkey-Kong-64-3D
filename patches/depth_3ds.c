// The camera's wall avoidance and the sun's glare look at the depth of the
// last picture at a few points: here. The renderer has one depth for each 8x8
// block and writes only the block's first pixel
// (RenderDesc::depth_to_rdram_blocks, main_3ds.cpp): whole blocks take an Old
// 3DS some 6 ms, and could only be written for every other picture there.
#ifdef DK64_3DS
#include "common_structs.h"
#include "patches_main.h"

typedef struct {
    s32 shift;
    s32 base;
} DepthRange;

extern DepthRange D_global_asm_80754BC4[8];     // by a depth's exponent
extern u16 *D_global_asm_8076A060;              // the depth buffer

RECOMP_PATCH u16 func_global_asm_80700AE4(s16 x, s16 y) {
    s16 *view = character_change_array->unk270;
    DepthRange *range;
    u16 depth;

    if (x < view[0] || view[2] < x || y < view[1] || view[3] < y) {
        return 0xFFFF;
    }
    depth = D_global_asm_8076A060[D_global_asm_80744490 * (y & ~7) + (x & ~7)];
    range = &D_global_asm_80754BC4[depth >> 13];
    return (u32)(range->base + (((depth >> 2) & 0x7FF) << range->shift)) >> 3;
}
#endif
