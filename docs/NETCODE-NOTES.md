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

## Known custom-transport precedent (MHWI Insect Glaive mod v62+)

From the v62 changelog (author's Google Drive package):

> Send to teammates in the same Recomp room: insect glaive action number, frame
> progress, playback speed and facing. The receiving end plays hunter/weapon pose
> independently. Covers World jump slash, jumping advancing slash, dancing jumps,
> aerial dodge, dive spike, clutch claw and feed-bug actions.
> "Uses Recomp's existing room connection, no extra port configuration."
> Log marker: `[IG visual net] peer` — messages received from teammates.
> Scope: visual only; position and damage remain on the native path.

Implications:

1. The virtual UDP channel accepts **extra application-level packets** alongside
   the vanilla protocol (the mod assigns itself a network mod id + port: see
   `mhgu.wilds_ig_art` manifest `network: {mod: 2591351489, port: 49732, version: 1, bytes: 64}`).
2. Vanilla animation state for *other* hunters is NOT sent as full animation data —
   otherwise the IG mod wouldn't need its own channel. So vanilla sync carries
   **action/state IDs** the remote client resolves locally. This is exactly the
   layer MHGU-Compat rewrites.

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
