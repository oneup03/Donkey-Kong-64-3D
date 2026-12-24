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
// Here a step always stands for 2 retraces, and a list that would not be
// drawn is not built (dk64_3ds_leave_out_list, asked when the step's logic is
// done): where it would wait too long for the one being drawn, or the logic is
// well behind, the step leaves its list out and the loop goes on without
// waiting. Every list that is built is drawn.
// Building one is a good part of a step on an Old 3DS, and a step for each
// one drawn or not kept the renderer waiting for the game: 22 heavy views
// were 14 fps, with 19 before the logic was held at 30 steps a second.
//
// What the logic takes from the drawing is still done where the list is left
// out: an actor in view is marked as drawn and its bones are built (the next
// step's logic runs on both), the sections in view are found. What a prop
// does a step at a time while it is drawn (it spins, fades, its texture
// scrolls) is caught up with as the next list is built
// (dk64_3ds_list_steps). D_global_asm_807444FC, the index of everything a
// list points at, stays on the pair of buffers not being drawn.
// The logic takes the last step's bones from the other one of the pair (what
// a hit touches, where it lands, what is held). After a list left out they
// are in this one, the other's are older: actors_bones_stay, last_index.
// The same goes for a prop that moves (a gate, a switch): the pose it stops in
// is copied to the other one a step later, by which time the index has to have
// changed. Where it had not, the copy went the wrong way or never, and an open
// gate was drawn closed every other time: the props' copies below. (The game's
// own did not always come either, for a prop that goes to sleep as it stops.)
//
// The game's delayed frees (func_global_asm_8061138C) count down once a
// step, a block going once the last list that can point at it is drawn.
// Here they count down once a list drawn: at the step's end as ever, or,
// where the loop went on, as the next list is handed over.
#ifdef DK64_3DS
#include "common_structs.h"
#include "patches_main.h"
#include "patch_helpers.h"

#define STEP_RETRACES 2         // a step's length, the game's own
#define MAX_UNDRAWN 2           // lists in a row left out: 30 steps a second down to 10 fps
#define MAX_BEHIND 5            // retraces behind before a step stands for more (the logic itself is too slow)
#define FORGET_BEHIND 12        // a hitch (a load, a save): not made up for
#define LATE 4                  // retraces behind before a list is left out for the logic's sake
#define COUNTS_A_RETRACE 781250 // osGetCount's 46.875 MHz
#define WORTH_IT 46875          // what a step with no list has to make up for: 1 ms
#define LONG_WAIT 468750        // a wait worth leaving a list out for in any case: 10 ms
#define MAIN_LIST 0x4D2         // the main list's message; 0x929 is the second one's

typedef struct {
    Actor *unk0;
    s32 unk4;
} GlobalASMStruct53;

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
extern GlobalASMStruct53 D_global_asm_807FB930[];   // the actors
extern u16 D_global_asm_807FBB34;                   // their number
extern int gameIsInAdventureMode(void);
extern int gameIsInDKTVMode(void);
extern u8 isIntroStoryPlaying(void);
void func_global_asm_80611730(void);
void func_global_asm_8062FF10(f32 (*arg0)[4], f32 (*arg1)[4]);
void hud_3ds_next_list(s32 handed_over);     // hud_3ds.c

static u8 s_steady = FALSE;     // the clock below is running
static u8 s_handed_over = FALSE;    // a main list handed over, its message not taken yet
static u8 s_in_flight = FALSE;  // the loop went on with the main list handed over not yet drawn
static u8 s_frees_owed = FALSE; // the delayed frees' count left out at a step's end
static u8 s_left_out = FALSE;   // the step's list is left out
static u8 s_keep_next = FALSE;  // the next list is not to be left out
static u8 s_undrawn = 0;        // steps since the last list handed over, their lists left out
static s32 s_logic_clock = 0;   // the retrace the logic has reached
// osGetCount at the step's start, at the end of its logic, and as the list being drawn was handed over
static u32 s_step_began = 0, s_logic_done = 0, s_list_began = 0;
// How long each takes of late, in counts: a step up to its list, the list and
// the rest of the step, the rest of a step with no list, a list's drawing.
static u32 s_logic_time = 0, s_build_time = 0, s_rest_time = 0, s_draw_time = 0;

// Not in the arcade games, the menus, the DK TV demos (recorded input) or
// the intro story (timed to its music), nor from a map's change on: the
// load frees what the list being drawn points at.
static s32 steady_logic_applies(void) {
    return is_cutscene_active <= 1 && cc_number_of_players < 2 && D_global_asm_8076A0A4 == 0 &&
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
        // How long it took: at most so long, where nothing waited for it.
        u32 time = osGetCount() - s_list_began;
        if (flag == OS_MESG_BLOCK || time < s_draw_time) {
            s_draw_time = time;
        }
        s_handed_over = FALSE;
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

// (A load or a stall is no measure of the steps after it.)
static void average(u32 *time, u32 last) {
    last = MIN(last, 6 * COUNTS_A_RETRACE);
    *time += (s32)(last - *time) / 4;
}

// Asked once a step, its logic done and its list not begun: whether to leave
// the list out, as it would wait too long for the one being drawn or the logic
// is late.
s32 dk64_3ds_leave_out_list(void) {
    u32 id;
    s32 behind, gain, room, wait;

    s_left_out = FALSE;
    s_logic_done = osGetCount();
    average(&s_logic_time, s_logic_done - s_step_began);
    // (Nor where the game is about to pause, two steps after it was asked to:
    // paused, a sprite takes its matrix from the other one of the pair.)
    if (!s_steady || s_keep_next || s_undrawn >= MAX_UNDRAWN || (global_properties_bitfield & 3) == 1 || !steady_logic_applies()) {
        s_keep_next = FALSE;
        return FALSE;
    }
    while (take_list_message(OS_MESG_NOBLOCK, &id)) {}
    behind = D_global_asm_80767A40.frame_count - (s_logic_clock + (s32)D_global_asm_80744478);
    // What a step with no list makes up for, and how long this one's may wait:
    // as long as two such steps make up for. Else every other list is left
    // out, which keeps the pictures evenly spaced too.
    gain = STEP_RETRACES * COUNTS_A_RETRACE - (s32)(s_logic_time + s_rest_time);
    room = MAX(0, gain) * 2 - behind * COUNTS_A_RETRACE;
    if (gain < WORTH_IT || s_undrawn != 0) {
        // Not for being late: where the logic alone takes a whole step, no
        // list left out makes up for anything, and two in a row show.
        room = MAX(room, LONG_WAIT);
    } else if (behind >= LATE) {
        s_left_out = TRUE;
    }
    if (s_handed_over) {
        wait = (s32)(s_draw_time - (s_logic_done - s_list_began)) - (s32)s_build_time;
        s_left_out |= wait > room;
    }
    return s_left_out;
}

// The next list built has something that has to be drawn: the picture of the
// screen a transition or the pause menu starts from (patches_framebuffer.c).
void dk64_3ds_keep_next_list(void) {
    s_keep_next = TRUE;
}

// The step's list is left out: what is drawn returns before it draws.
s32 dk64_3ds_list_left_out(void) {
    return s_left_out;
}

// The steps the list being built stands for: one, and those left out before it.
s32 dk64_3ds_list_steps(void) {
    return s_undrawn + 1;
}

// Whether the delayed frees' count (patches_main.c) has to wait: a list the
// loop did not wait for is being drawn, and what it points at must stay. The
// count is made up for as the next list is handed over. Never twice between
// two lists: a count that goes ahead settles the one owed.
s32 dk64_3ds_hold_frees(void) {
    s_frees_owed = s_in_flight;
    return s_in_flight;
}

// The delayed frees' table is full, in the middle of a step (patches_heap.c):
// nothing else ends the wait above before the step does.
void dk64_3ds_finish_list(void) {
    if (s_in_flight) {
        wait_for_list(MAIN_LIST);
    }
}

// The step's list was left out, and the index stays: the bones it built are
// where the next step builds its own. An actor's readers take them from there
// where unk88 says they are the step's own already.
static void actors_bones_stay(void) {
    s32 i;

    for (i = 0; i < D_global_asm_807FBB34; i++) {
        LedgeInfo *info = D_global_asm_807FB930[i].unk0->ledge_info_pointer;
        if (info != NULL) {
            info->unk88 = object_timer + 1;     // (the caller counts the step next)
        }
    }
}

// The index the last step wrote at, and the one of the step before it. (What
// that one wrote is gone after two lists left out: the last step's.)
static s32 last_index(void) {
    return (s_undrawn != 0) ? D_global_asm_807444FC : D_global_asm_807444FC ^ 1;
}

static s32 index_before_last(void) {
    return (s_undrawn == 1) ? D_global_asm_807444FC ^ 1 : D_global_asm_807444FC;
}

// Where a hit lands on an actor, from the world to the bone that is hit. The
// game takes the bones the step's own will replace.
RECOMP_PATCH void func_global_asm_80675180(LedgeInfo *arg0, f32 arg1, f32 arg2, f32 arg3, LedgeInfo8C *arg4, f32 *arg5, f32 *arg6, f32 *arg7) {
    f32 sp70[4][4];
    f32 sp30[4][4];
    Mtx *temp = arg0->unk74[index_before_last()];

    if (arg4->unk20 == -1) {
        _memcpy(sp70, arg0->unk70, 0x40);
    } else {
        guMtxL2F(sp70, &temp[(u32)arg4->unk20 / sizeof(Mtx)]);
    }
    func_global_asm_8062FF10(sp30, sp70);
    guMtxXFMF(sp30, arg1, arg2, arg3, arg5, arg6, arg7);
}

typedef struct {
    f32 unk0;
    f32 unk4;       // where on the bone
    f32 unk8;
    f32 unkC;
    s32 unk10;
    s32 unk14;      // which of the actor's spheres, from 1
    s32 unk18;
} Struct80675380;

// The same back to the world, a step later: which way the actor is thrown.
RECOMP_PATCH void func_global_asm_80675478(Actor *arg0, Struct80675380 *arg1, f32 *arg2, f32 *arg3) {
    LedgeInfo *info = arg0->ledge_info_pointer;
    LedgeInfo8C *sphere = info->unk8C;
    f32 sp4C[4][4];
    f32 x, y, z;
    s32 i;

    for (i = arg1->unk14 - 1; i != 0; i--) {
        sphere = sphere->next;
    }
    if (sphere->unk20 == -1) {
        _memcpy(sp4C, info->unk70, 0x40);
        guMtxXFMF(sp4C, arg1->unk4, arg1->unk8, arg1->unkC, &x, &y, &z);
    } else {
        guMtxXFML(&info->unk74[last_index()][(u32)sphere->unk20 / sizeof(Mtx)], arg1->unk4, arg1->unk8, arg1->unkC, &x, &y, &z);
    }
    *arg2 = x;
    *arg3 = z;
}

// The matrices of a prop's parts to copy to the other one of the pair, once
// that is the step's own. The game runs them with the prop's next step
// (func_global_asm_806506E8), and a prop at rest may have none.
#define PROP_COPIES 0x28

typedef struct {
    void *prop;     // its unk78, NULL: none
    u8 *from;
    u8 *to;
    u8 index;       // to's
} PropCopy;

extern PropCopy D_global_asm_807F6960[];
extern void raiseException(u8 arg0, s32 arg1, s32 arg2, s32 arg3);

static void prop_copy_run(PropCopy *copy) {
    _memcpy(copy->to, copy->from, sizeof(Mtx));
    copy->prop = NULL;
}

// Those due as a list is handed over and the index changes, whatever their
// props do. (A prop freed takes its copies along, a map's load all of them,
// but for the arcade games': not theirs, steady_logic_applies.)
static void props_copies_run(void) {
    s32 i;

    for (i = 0; i < PROP_COPIES; i++) {
        PropCopy *copy = &D_global_asm_807F6960[i];
        if (copy->prop != NULL && copy->index == (D_global_asm_807444FC ^ 1)) {
            prop_copy_run(copy);
        }
    }
}

// Adds one. A part at rest asks each step, and with the index the same for up
// to three of them the table would fill with the one copy.
RECOMP_PATCH void func_global_asm_8065054C(void *prop, u8 *from, u8 *to) {
    PropCopy *unused = NULL;
    u8 index = D_global_asm_807444FC ^ 1;
    s32 i;

    for (i = 0; i < PROP_COPIES; i++) {
        PropCopy *copy = &D_global_asm_807F6960[i];
        if (copy->prop == NULL) {
            if (unused == NULL) {
                unused = copy;
            }
        } else if (copy->from == from && copy->to == to && copy->index == index) {
            return;
        }
    }
    if (unused == NULL) {
        raiseException(0xB, 0, 0, 0);
        return;
    }
    unused->prop = prop;
    unused->from = from;
    unused->to = to;
    unused->index = index;
}

// An animation of a prop stops: both of the pair get the last step's pose.
// The game takes it from the other one, always, and copies it here a step
// late. Here it comes at once, or, after a list left out, goes from here to
// the other one when that is drawn.
RECOMP_PATCH void func_global_asm_8064FA7C(void *prop, u8 **animation) {
    u8 *model = *animation;
    s32 last = last_index();
    u8 *from = ((u8 **)prop)[last];
    u8 *to = ((u8 **)prop)[last ^ 1];
    u8 *part = model + 0x3C;
    s32 i, j;

    for (i = 0; i < model[0x39]; i++, part += 8 + model[0] * 0x24) {
        u32 offset = *(u32 *)part;
        if (last == D_global_asm_807444FC) {
            func_global_asm_8065054C(prop, from + offset, to + offset);
            continue;
        }
        // (Not over a pose still to be copied from here: that is the last.)
        for (j = 0; j < PROP_COPIES; j++) {
            PropCopy *copy = &D_global_asm_807F6960[j];
            if (copy->prop == prop && copy->from == to + offset) {
                prop_copy_run(copy);
                break;
            }
        }
        if (j == PROP_COPIES) {
            _memcpy(to + offset, from + offset, sizeof(Mtx));
        }
    }
}

// Hands a display list over.
RECOMP_PATCH void func_global_asm_80610044(void *arg0, s32 arg1, u8 arg2, u8 arg3, s32 arg4, u8 arg5) {
    GfxTask05A8 *task;
    u32 id;

    if (D_global_asm_80744460 != 0) {
        return;
    }
    while (s_in_flight && take_list_message(OS_MESG_NOBLOCK, &id)) {}
    if (arg4 == MAIN_LIST) {
        s_step_began = osGetCount();
        if (s_left_out) {
            // Nothing to hand over. The caller flips the index next: flipped
            // here too, as the other pair of buffers may still be drawn from.
            s_left_out = FALSE;
            D_global_asm_807444FC ^= 1;
            actors_bones_stay();
            hud_3ds_next_list(FALSE);
            return;
        }
    }
    if (s_in_flight) {
        wait_for_list(MAIN_LIST);
    }
    if (arg4 == MAIN_LIST && steady_logic_applies()) {
        props_copies_run();
    }
    s_undrawn = 0;
    if (s_frees_owed) {
        func_global_asm_80611730();     // (settles it)
    }
    if (arg4 == MAIN_LIST) {
        s_handed_over = TRUE;
        s_list_began = osGetCount();
        hud_3ds_next_list(TRUE);
    }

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

// Waits for a display list to be drawn, after the step. Not where the step's
// own list was left out: the loop goes on.
RECOMP_PATCH void func_global_asm_80610268(u32 arg0) {
    u32 id;

    if (arg0 == MAIN_LIST) {
        if (s_left_out) {
            s_undrawn++;
            average(&s_rest_time, osGetCount() - s_logic_done);
        } else {
            average(&s_build_time, osGetCount() - s_logic_done);
            // Forgotten bit by bit while no list is left out: one step that
            // took long would keep the next ones from ever being tried.
            s_rest_time -= s_rest_time / 16;
        }
        while (s_handed_over && take_list_message(OS_MESG_NOBLOCK, &id)) {}
        if (!s_handed_over) {
            return;     // drawn already
        }
        if (s_left_out && steady_logic_applies()) {
            s_in_flight = TRUE;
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
