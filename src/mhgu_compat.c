/**
 * MHGU-Compat — one-sided moveset fallback shim (PROTOTYPE SKELETON)
 *
 * Forge plugin (.nro) for MHGURecomp / gu-native.
 *
 * Goal: hook the outgoing hunter-action encoder and rewrite modded action IDs
 * to native GU animation IDs (fallback tables in mappings/*.ini), so remote
 * players without the moveset mods never see broken/sliding hunters.
 *
 * NOTE: hook addresses and Forge SDK call signatures below are placeholders
 * pending reverse engineering — see docs/NETCODE-NOTES.md for the hunt.
 * Do not ship this build; it compiles but is inert until targets are wired.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forge SDK surface (adjust to the SDK version you build against)     */
/* ------------------------------------------------------------------ */
/* Forge plugins typically:                                            */
/*   - export an entry point invoked by the plugin loader              */
/*   - use forge_hook(addr, detour) for inline hooks                   */
/*   - register a Forge-menu UI section for options                    */
/* Real symbols live in the Forge SDK headers; wire them here.         */

#define PLUGIN_ID      "mhgu.compat"
#define PLUGIN_VERSION "0.1.0-proto"

#define MAX_MAPPINGS   512

typedef struct {
    uint32_t modded_id;   /* action id as emitted by the source mod     */
    uint32_t native_id;   /* native GU action id (exists on all clients)*/
    uint32_t weapon;      /* weapon code the row applies to (w01..w14)  */
    bool     verified;    /* author-verified row (else skipped in load) */
} mapping_row;

typedef struct {
    mapping_row rows[MAX_MAPPINGS];
    int         count;
    /* plugin options */
    bool enabled;
    bool auto_off_solo;
    uint32_t default_native;
    bool in_hub;          /* updated by peer/hub detection              */
} compat_state;

static compat_state g;

/* ------------------------------------------------------------------ */
/* Fallback lookup                                                     */
/* ------------------------------------------------------------------ */

static const mapping_row *find_row(uint32_t weapon, uint32_t modded_id) {
    for (int i = 0; i < g.count; ++i) {
        const mapping_row *r = &g.rows[i];
        if (r->weapon == weapon && r->modded_id == modded_id && r->verified)
            return r;
    }
    return NULL;
}

/**
 * Called from the encoder hook. Returns the action id that should actually
 * leave the network for the local hunter.
 *
 * weapon:     native weapon code of the local hunter
 * modded_id:  action id the moveset mod put in the state
 */
uint32_t compat_rewrite_action(uint32_t weapon, uint32_t modded_id) {
    if (!g.enabled)
        return modded_id;
    if (g.auto_off_solo && !g.in_hub)
        return modded_id;   /* single player: pass through untouched */

    const mapping_row *r = find_row(weapon, modded_id);
    if (r)
        return r->native_id;
    return g.default_native; /* unknown modded action → safe native default */
}

/* ------------------------------------------------------------------ */
/* Hooks (addresses TBD — see docs/NETCODE-NOTES.md)                   */
/* ------------------------------------------------------------------ */

/* TODO(1): outgoing hunter-state encoder.
 *   Detour around the point where the local hunter's action id is packed
 *   for broadcast; call compat_rewrite_action(weapon, id) with the value
 *   before it is serialized.
 */
// static uint32_t detour_hunter_state_encoder(...) { /* ... */ }

/* TODO(2): hub/peer detection (pattern: morerokk Lag Compensation).
 *   Maintain g.in_hub = (peer_count > 0) so solo play never pays the
 *   lookup cost and never alters offline behavior.
 */

/* TODO(3): Forge menu section (mirror plugin.ini options):
 *   enabled / auto_off_solo / default_native / per-table load status.
 */

/* ------------------------------------------------------------------ */
/* Table loading                                                       */
/* ------------------------------------------------------------------ */

/* TODO(4): parse mappings/*.ini next to the plugin.
 * Schema in docs/MAPPING-FORMAT.md. Rows not marked verified are skipped.
 * Source-mod identity is kept for conflict detection (two mods touching
 * the same action id → log a warning, first table wins).
 */
bool compat_load_tables(void) { /* parse INIs into g.rows */ return true; }

/* ------------------------------------------------------------------ */
/* Plugin entry point (wired to the Forge loader in the real build)    */
/* ------------------------------------------------------------------ */

void plugin_init(void) {
    memset(&g, 0, sizeof(g));
    g.enabled          = true;
    g.auto_off_solo    = true;
    g.default_native   = 0x0000; /* native "none/idle" passthrough */
    compat_load_tables();
    /* TODO: register Forge menu UI + hooks here */
}
