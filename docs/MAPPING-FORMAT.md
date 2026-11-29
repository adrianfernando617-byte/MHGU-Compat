# Mapping table format

Each moveset mod gets one INI under `mappings/`. The plugin loads every `*.ini`
at boot and builds an in-memory lookup: `modded action id → native GU animation id`.

## File schema

```ini
; mappings/wilds-ls.ini
[meta]
; source mod identity (informational, for conflict detection)
source_mod      = mhgu.wilds_ls
source_repo     = https://github.com/zeta233/MHGU-Wilds-Long-Sword
; weapon affected (w13 = insect glaive, w01 = great sword, ... ; see native weapon IDs)
weapon          = w01
; plugin version this table was validated against
validated_against = v0.353

[fallbacks]
; modded action id (as identified by the source mod's plugin)
;   → native GU action/animation id that every client can render
; format: <modded_id> = <native_id>@<native_weapon>
;
; example placeholders — DO NOT SHIP UNVERIFIED:
; 0x2010 = 0x0101@w01   ; Wilds helm breaker → GU aerial spirit slash (flying)
; 0x2011 = 0x0080@w01   ; Wilds spirit charge hold → GU charged slash idle
```

## Rules

1. **One line per modded action.** Unknown actions fall through to the plugin's
   global default (`[plugin] default_native`, see below).
2. **Native targets must exist in vanilla 1.4.0 data.** Nothing is streamed:
   the remote client renders the ID from its own game files.
3. **Damage never comes from the mapping.** The mapping only rewrites what leaves
   the encoder. Damage numbers stay on the sender's native damage path.
4. **Prefer visually similar + duration-close native moves** so remote players'
   hit reaction and your animation don't drift far apart.
5. Mark unverified rows with a leading `;` comment — the loader skips them.

## Global plugin defaults (plugin.ini)

```ini
[plugin]
enabled          = 1
; action emitted when a modded id has no table row:
default_native   = 0x0000   ; 0 = let the native "idle/none" through
; disable rewriting entirely when no peers are in the hub
auto_off_solo    = 1
```
