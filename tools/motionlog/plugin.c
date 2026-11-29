/**
 * MHGU-Compat motion logger — diagnostic Forge plugin (.nro) for
 * MHGURecomp / gu-native.
 *
 * Purpose: log every native motion play (motion id, player, frame, rate) that
 * goes through the port's motion function, so the community can build the
 * native fallback tables for MHGU-Compat (see mappings/*.ini).
 *
 * Usage: install the mod, open the training area with the weapon whose native
 * moves you want mapped, perform each move once; the port's log (log.txt)
 * gets one "[mhgu-compat] motion ..." line per play.
 *
 * Hook pattern copied from the MHWI Insect Glaive mod (MIT) which validates
 * and hooks the same translated address. Expected original word at
 * FN_MOTION: 0xe92d4bf0 (push {r4-r11,lr}) — or 0xe51ff004 when Forge has
 * already installed another plugin's trampoline there (chained hooks).
 *
 * Build: python3 build.py   (needs ld.lld + zig; see README)
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "cpu.h"
#include "engine_module_api.h"

/* IG player class vtable: LD32(pl)==0x1950450 identifies an Insect Glaive
 * player object (same check the MHWI IG mod uses). WEAPON_VT 0x1952088 is
 * the IG weapon object class. */
#define IG_PLAYER_VT 0x1950450u
#define WEAPON_VT_IG 0x1952088u

/* The translated motion-play function the mods hook. */
#define FN_MOTION 0x73a1dcu
#define FN_MOTION_ORIGINAL_WORD 0xe92d4bf0u
#define FORGE_TRAMPOLINE_WORD   0xe51ff004u

typedef struct { uint32_t target, detour, original, context, cell, has_context; } ForgeHook;
extern ForgeHook forge_hook_create(void *, void *, void **);
extern void forge_log_trace(const char *, ...);
extern void ml_detour_0(void);          /* bridge.S */
extern void ml_native_call(Cpu *, uint32_t);

static const MhguHost host = {.api = 1, .log = forge_log_trace, .port_version = "0.17.7"};

static void *original_motion;
static bool active;
static uint32_t logged_count;

/* At the hook, the Cpu image holds the incoming registers:
 *   r0 = player, r1 = 0, r2 = motion id, r3 = 0
 *   r13 = host pointer to the copied incoming stack args:
 *         [0] = 5th arg (0), [1] = frame (float), [2] = rate (float)      */
static void motion_log(Cpu *c) {
    uint32_t pl = c->r[0];
    uint32_t id = c->r[2];
    if (id == 0xFFFF) return;   /* sentinel: stop/none */
    uint32_t *args = (uint32_t *)(uintptr_t)c->r[13];
    uint32_t a0 = 0, a1 = 0, a2 = 0, a3 = 0;
    if (args) { a0 = args[0]; a1 = args[1]; a2 = args[2]; a3 = args[3]; }
    uint32_t cls = pl ? LD32(pl) : 0;
    uint32_t wep = pl ? LD32(pl + 0x23a0) : 0;
    if (cls == IG_PLAYER_VT) {
        ++logged_count;
        /* raw stack words: exact frame/rate arg position varies by caller */
        host.log("[mhgu-compat] motion id=%u pl=%08x wep=%08x r1=%u r3=%u args=[%08x %08x %08x %08x]\n",
                 id, pl, wep, c->r[1], c->r[3], a0, a1, a2, a3);
    }
}

void ig_dispatch(Cpu *c, unsigned index) {
    if (index != 0) return;
    motion_log(c);
    if (original_motion) ml_native_call(c, (uint32_t)(uintptr_t)original_motion);
    else c->r[0] = 0;
}

__attribute__((visibility("default"))) void forge_onLoad(void *out) {
    uint16_t *version = out;
    memset(out, 0, 72);
    version[0] = 1; version[1] = 5; version[2] = 1;
    const char name[] = "MHGU-Compat motionlog v1";
    memcpy((char *)out + 6, name, sizeof name);
}

__attribute__((visibility("default"))) void forge_onInit(void) {
    if (active) return;
    uint32_t word = LD32(FN_MOTION);
    if (word != FN_MOTION_ORIGINAL_WORD && word != FORGE_TRAMPOLINE_WORD) {
        host.log("[mhgu-compat] incompatible game code at %08x (word %08x); inactive\n",
                 FN_MOTION, word);
        return;
    }
    original_motion = NULL;
    ForgeHook hook = forge_hook_create((void *)(uintptr_t)FN_MOTION,
                                       (void *)ml_detour_0, &original_motion);
    (void)hook;
    if (!original_motion) {
        host.log("[mhgu-compat] forge_hook_create failed for %08x; inactive\n", FN_MOTION);
        return;
    }
    active = true;
    host.log("[mhgu-compat] motion logger ready; every motion play is logged below\n");
}

/* Freestanding libc bits (same pattern as the IG mod's plugin.c). */
void *memcpy(void *d, const void *s, size_t n) {
    uint8_t *a = d; const uint8_t *b = s;
    while (n--) *a++ = *b++;
    return d;
}
void *memset(void *d, int v, size_t n) {
    uint8_t *a = d;
    while (n--) *a++ = (uint8_t)v;
    return d;
}
void __aeabi_memcpy(void *d, const void *s, size_t n) { memcpy(d, s, n); }
void __aeabi_memcpy4(void *d, const void *s, size_t n) { memcpy(d, s, n); }
void __aeabi_memcpy8(void *d, const void *s, size_t n) { memcpy(d, s, n); }
void __aeabi_memclr(void *d, size_t n) { memset(d, 0, n); }
void __aeabi_memclr4(void *d, size_t n) { memset(d, 0, n); }
void __aeabi_memclr8(void *d, size_t n) { memset(d, 0, n); }
