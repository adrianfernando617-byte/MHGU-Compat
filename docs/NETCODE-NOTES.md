# Netcode research notes

Working notes for the reverse-engineering phase. Everything here comes from
published mod documentation (READMEs/changelogs) — verify against disassembly.

## Context

- MHGU online is peer-based: each client computes its own hits and reports them.
  Vanilla GU only trusts the host's view (no lag compensation); **MHGURecomp ships
  built-in lag compensation** ("networking fixes and improved netcode, similar to
  newer-gen Monster Hunter games" — README, Multiplayer section).
- morerokk's Lag Compensation plugin (GameBanana 738863) implements the same
  client-reported-damage model for emulators and includes **network presence
  detection**: it detects peers running the plugin and disables itself otherwise.
  This pattern is reusable for our handshake.
- Both ports reimplement the Switch "Local Wireless" transport as a virtual UDP
  layer. gu-native additionally runs community hub servers with matchmaking keys,
  and advertises crossplay with emulators.

## CONFIRMED: custom-transport precedent (MHWI Insect Glaive mod, source v65)

Verified directly from the mod's own source package (MHWI虫棍v1.6源码.zip, `recomp-v65/`):

- `remote_animation.h` — visual-only protocol on Recomp's virtual local-play network:
  - UDP port `49731` (`IG_VISUAL_PORT`); the companion art mod (强化急袭斩) uses `49732`
  - Packet (60 bytes): `magic, mod, version, session, sequence, slot, area, motion, epoch, frame(float), rate(float), q[4](float)`
  - It patches the *remote* hunter's motion via the native motion function (`FN_MOTION = 0x73a1dc`), weapon-grip bones, and playback rate — position/damage stay native
  - Synced motions whitelist: `5230, 5232, 5236-5239, 5241-5243, 5244-5251` — the mod's custom motion range sits at **5230+** in the replaced `w13.arc`

Modded motion IDs → move names (from the mod's own defines):

| Motion | Define | Move |
|---|---|---|
| 5230 | `MOTION_CLAW_DIVE` | clutch claw dive |
| 5232 | `MOTION_CLAW_REEL` | claw reel |
| 5236-5239 | `DODGE_MOTION_F/R/L/B` | World air dodges |
| 5241 | `MOTION_CLAW_ATTACK` | claw attack (attached) |
| 5242 | `MOTION_CLAW_RELEASE` | claw release |
| 5243 | `CHARGE_MOTION` | kinsect feed/charge ("World306 → 5243") |
| 5244/5245 | `SLASH_PLAIN/RED_MOTION` | World jump slash (plain/red) |
| 5246/5247 | `ADVANCE_PLAIN/RED_MOTION` | jumping advancing slash (plain/red; "World159/194 → GU aerial A") |
| 5248 | `DANCE_MOTION` | dancing jumps (舞踏跳跃) |
| 5249 | `AERIAL_FALL_MOTION` | aerial fall |
| 5250/5251 | `AIR_MOTION`/`LAND_MOTION` | airborne balance / landing |

Implications:

1. The virtual UDP channel accepts **extra application-level packets** alongside
   the vanilla protocol (the mod assigns itself a network mod id + port: see
   `mhgu.wilds_ig_art` manifest `network: {mod: 2591351489, port: 49732, version: 1, bytes: 64}`).
2. Vanilla animation state for *other* hunters is NOT sent as full animation data —
   otherwise the IG mod wouldn't need its own channel. So vanilla sync carries
   **action/state IDs** the remote client resolves locally. This is exactly the
   layer MHGU-Compat rewrites.

## Vanilla motion data facts (from the user's own game files, 1.4.0)

Verified from the local romfs (`arc/player/quest/w13.arc`, Build ID matches FB08F1D2...):

- ARC format (matches gu-native `runtime/arcmerge.c`): header 12 B (`ARC\0`, u16 version=17, u16 count), entries 80 B (`name[64]`, type, csize, size+flags, offset), blobs zlib-compressed
- Motion LMTs: `player\mot\w13\w13` = **256 motions**, `player\mot\w13\w13_sa` = **154**, `weapon\bug\mot\bug` = **41**; kinsect feed lives with the IG motions
- Command FSMs (`XFS` databases with columns `act_st/act_no/act_param/cmd_type/cmd_param0-3`) live in `w13_m*.arc` (one per style), paths `player\cmd\w13\plcmd_w13_0x0010_005a`
- The mod's custom motions occupy ids **5230-5251**, immediately after the vanilla w13 id range (which ends ≤ 5229); the mod invokes native motion **5102** (aerial recovery) via the native motion function
- No static global id→LMT table was found in `main` (motion ids are resolved at runtime); ids like FN_MOTION=0x73a1dc used by mods are **translated-function addresses in the Recomp runtime**, not ARM function entries (the ARM image has no BL callers there)

## Targets to locate (RE TODO)

For each port (MHGURecomp, gu-native):

1. **Outgoing hunter-state encoder** — function that serializes the local hunter's
   current action/state for broadcast. Hints:
   - The IG mod already touched "insect state 680af4" and "target resolution 680e64"
     (standalone aim module notes) and camera `224e54` / `DO4ab670` — the insect
     state cache sits near hunter state management.
   - Look for the serializer that packs action id + facing for the local hunter
     (32-bit ARM, Switch 1.4.0 base).
2. **The vanilla action-ID field width/semantics** in that packet (which bytes the
   remote client turns into an animation).
3. **In-hub peer detection** the Lag Compensation plugin uses, for `auto_off_solo`.

## Proposed rewrite strategy

- Hook the encoder's action-id emit point.
- Look up `(weapon, modded_id)` in the loaded tables; on hit, substitute the
  native fallback id before serialization.
- Unknown modded ids → `default_native` from plugin.ini.
- Never touch damage fields; they flow through native reporting already.

## Non-goals

- Streaming custom animation data to peers (requires the mod on both sides —
  that's the per-mod protocols' job, e.g. `[IG visual net]`).
- Replacing damage/netcode — already solved by the ports.
