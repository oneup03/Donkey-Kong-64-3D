// The game's logic kept at its own 30 steps a second when the drawing is
// slower (an Old 3DS).
//
// The main loop hands over the display list of the step before, runs a step
// (which builds the next list), then waits until the list handed over is
// drawn: a step a frame drawn, so at 20 fps the game steps 20 times a second.
// Only some 14 functions make up for that with D_global_asm_80744478 (the
// retraces a step stands for), and the rest counts steps, so what was tuned
// at 2 retraces a step comes apart at 3:
// - Dogadon's death: his animation follows the lag, the cutscene event that
//   gives the boss key (95 steps in) and his fall (25 steps) don't. At 3 the
//   fall ends 11 steps before the event, and the key never comes.
// - The Kongs' speed along the ground follows the lag, their gravity
//   doesn't: a leap from a vine goes half as far again, past the next vine.
//
// Here a step always stands for 2 retraces. When the logic is behind the
// clock and the list handed over is still being drawn, the loop goes on
// without waiting: the next step builds its list over the one just built,
// which is never drawn (D_global_asm_807444FC, the index of everything a
// list points at, stays on the pair of buffers not being drawn).
#ifdef DK64_3DS
#include "common_structs.h"
#include "patches_main.h"
#include "patch_helpers.h"

DECLARE_FUNC(s32, recomp_get_steady_logic);

#define STEP_RETRACES 2         // a step's length, the game's own
#define MAX_UNDRAWN 2           // steps in a row not drawn: 30 a second down to 10 fps
#define MAX_BEHIND 5            // retraces behind before a step stands for more (the logic itself is too slow)
#define FORGET_BEHIND 12        // a hitch (a load, a save): not made up for
#define MAIN_LIST 0x4D2         // the main list's message; 0x929 is the second one's

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    void *unkC;
    s32 unk10;
    s32 unk14;
    u8 *rspBootText;
    u32 rspBootTextSize;
    void *unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    void *unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    void *unk40;
    s32 unk44;
    void *unk48;
    s32 unk4C;
    void *unk50;
    void *unk54;
    s32 unk58;
    s32 unk5C;
} GfxTask05A8;

extern u8 D_805FB000;           // the RSP boot code
extern u8 D_805FB0D0;           // its end
extern s8 D_global_asm_80746834;
extern u8 D_global_asm_8076AF20[];
extern u8 D_global_asm_8076B320[];
extern void *D_global_asm_807F0570[];
extern s32 D_global_asm_807F0588[];
extern u8 *D_global_asm_807F05A4;
extern s32 D_global_asm_807F0984;
extern GfxTask05A8 D_global_asm_807F05A8[][2];
extern s32 D_global_asm_8076A0A4;
extern Actor *gCurrentActorPointer;
extern int gameIsInAdventureMode(void);
extern int gameIsInDKTVMode(void);
extern u8 isIntroStoryPlaying(void);

static u8 s_steady = FALSE;     // the clock below is running
static u8 s_in_flight = FALSE;  // the loop went on with the main list handed over not yet drawn
static u8 s_undrawn = 0;        // steps since, whose lists are not drawn
static s32 s_logic_clock = 0;   // the retrace the logic has reached

// Not in the arcade games, the menus, the DK TV demos (recorded input) or
// the intro story (timed to its music), nor from a map's change on: the
// load frees what the list being drawn points at.
static s32 steady_logic_applies(void) {
    return recomp_get_steady_logic() && is_cutscene_active <= 1 && cc_number_of_players < 2 && D_global_asm_8076A0A4 == 0 &&
        !(D_global_asm_8076A0B1 & 1) && gameIsInAdventureMode() && !gameIsInDKTVMode() && !isIntroStoryPlaying();
}

// Takes one list's message off the queue. FALSE if none was there.
static s32 take_list_message(s32 flag, u32 *id) {
    u32 msg = 0;

    if (osRecvMesg(&D_global_asm_807659E8.mq, (OSMesg *)&msg, flag) == -1) {
        return FALSE;
    }
    D_global_asm_807F059C[msg >> 0x10] = 0;
    *id = msg & 0xFFFF;
    if (*id == MAIN_LIST) {
        s_in_flight = FALSE;
    }
    return TRUE;
}

static void wait_for_list(u32 list) {
    u32 id;

    do {
        D_global_asm_80746834 = 8;
        take_list_message(OS_MESG_BLOCK, &id);
        D_global_asm_80746834 = 0;
    } while (id != list);
}

// TRUE while a list is being drawn that the loop did not wait for: what it
// points at must stay (the deferred frees, patches_main.c).
s32 dk64_3ds_list_in_flight(void) {
    return s_in_flight;
}

// Hands a display list over.
RECOMP_PATCH void func_global_asm_80610044(void *arg0, s32 arg1, u8 arg2, u8 arg3, s32 arg4, u8 arg5) {
    GfxTask05A8 *task;
    u32 id;

    if (D_global_asm_80744460 != 0) {
        return;
    }
    while (s_in_flight && take_list_message(OS_MESG_NOBLOCK, &id)) {}
    if (s_in_flight) {
        if (arg4 == MAIN_LIST && steady_logic_applies()) {
            // Not drawn. The caller flips the index next: flipped here too,
            // so the step builds over this list.
            D_global_asm_807444FC ^= 1;
            return;
        }
        wait_for_list(MAIN_LIST);
    }
    s_undrawn = 0;

    task = &D_global_asm_807F05A8[arg2][D_global_asm_807444FC];
    D_global_asm_807F059C[arg2] = 1;
    task->unk10 = 1;
    task->unk14 = 0;
    task->rspBootText = &D_805FB000;
    task->rspBootTextSize = (u32)&D_805FB0D0 - (u32)&D_805FB000;
    task->unk20 = D_global_asm_807F0570[arg2];
    task->unk28 = D_global_asm_807F0588[arg2];
    task->unk24 = 0x1000;
    task->unk2C = 0x800;
    task->unk30 = D_global_asm_8076AF20;
    task->unk34 = 0x400;
    task->unk38 = (s32)D_global_asm_807F05A4;
    task->unk3C = (s32)&D_global_asm_807F05A4[D_global_asm_807F0984];
    task->unk40 = arg0;
    task->unk44 = arg1 * 8;
    task->unk48 = D_global_asm_8076B320;
    task->unk4C = 0xC00;
    task->unk0 = 0;
    task->unk54 = &D_global_asm_807659E8;
    task->unk58 = (arg2 << 0x10) | arg4;
    task->unk8 = 3;
    if (arg3) {
        task->unk8 |= 0x40;
    }
    task->unkC = D_global_asm_80744470[D_global_asm_807444FC];
    task->unk50 = &D_global_asm_80767CD8;
    // (The cache write-backs do nothing here.)
    osSendMesg(&D_global_asm_80767A40.queue, (OSMesg)task, OS_MESG_BLOCK);
}

// Waits for a display list to be drawn, after the step.
RECOMP_PATCH void func_global_asm_80610268(u32 arg0) {
    u32 id;

    if (arg0 == MAIN_LIST) {
        while (take_list_message(OS_MESG_NOBLOCK, &id)) {
            if (id == MAIN_LIST) {
                return;
            }
        }
        // The step just run is not on the clock yet (dk64_3ds_steady_step).
        if (s_steady && s_undrawn < MAX_UNDRAWN && steady_logic_applies() &&
            D_global_asm_80767A40.frame_count - (s_logic_clock + (s32)D_global_asm_80744478) >= 1) {
            s_in_flight = TRUE;
            s_undrawn++;
            return;
        }
    }
    wait_for_list(arg0);
}

// Once a step, in place of the game's lag count (func_global_asm_80600674):
// the step just run goes on the clock, and a step ahead of it waits. FALSE
// where the game's own count applies.
s32 dk64_3ds_steady_step(void) {
    s32 behind;

    if (!steady_logic_applies()) {
        s_steady = FALSE;
        return FALSE;
    }
    if (!s_steady) {
        s_steady = TRUE;
        s_logic_clock = D_global_asm_80767A40.frame_count;
    } else {
        s_logic_clock += D_global_asm_80744478;
    }
    while (s_logic_clock - D_global_asm_80767A40.frame_count > 0) {
        yield_self();
    }
    behind = D_global_asm_80767A40.frame_count - s_logic_clock;
    if (behind > FORGET_BEHIND) {
        s_logic_clock = D_global_asm_80767A40.frame_count;
        behind = 0;
    }
    D_global_asm_80744478 = (behind > MAX_BEHIND) ? STEP_RETRACES + 1 : STEP_RETRACES;
    D_global_asm_8076AF10 = D_global_asm_80767A40.frame_count;
    return TRUE;
}

// Whether the actor's cutscene or script event has come (and takes it).
// Dogadon's first fight gives the boss key only if it comes while he falls
// (state 0x4D, progress 2). An event that comes after, with the logic slower
// than the fall allows for, is held a step and the fall's last step run
// again, which gives the key.
#define ACTOR_DOGADON 236
#define DOGADON_DYING 0x4D

RECOMP_PATCH s32 func_global_asm_80629148(void) {
    static u8 s_key_given = FALSE;
    static u8 s_again = FALSE;
    Actor *actor = gCurrentActorPointer;
    s32 event = (actor->unk6A & 0x100) != 0;

    if (actor->unk58 == ACTOR_DOGADON && actor->control_state == DOGADON_DYING && current_map == MAP_AZTEC_DOGADON) {
        if (actor->control_state_progress == 2) {
            s_key_given = event;
            s_again = FALSE;
        } else if (actor->control_state_progress == 3 && event && !s_key_given) {
            if (!s_again) {
                s_again = TRUE;
                actor->control_state_progress = 2;
                return FALSE;
            }
            s_again = FALSE;
            s_key_given = TRUE;
        }
    }
    if (event) {
        actor->unk6A &= ~0x100;
    }
    return event;
}
#endif
