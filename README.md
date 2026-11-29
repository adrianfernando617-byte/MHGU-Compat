# MHGU-Compat

**One-sided moveset compatibility shim for MHGU Recomp / gu-native.**

When you play online with 5th-gen weapon moveset mods (Wilds/World Long Sword, MHW Iceborne Insect Glaive, World Gunlance, Rise Switch Axe...), players without the mod see your hunter sliding, frozen or weaponless, because your custom animations don't exist on their client.

**MHGU-Compat fixes that with only YOU installing it.** It never tries to send the modded animation (impossible — the remote client has no such data). Instead, it hooks the outgoing hunter-action encoder in the port's netcode and **rewrites modded action IDs to the closest native GU animation ID**, which every client already has:

```
[you execute a modded move]
        ↓
Forge hook: hunter-state encoder (outgoing network path)
        ↓
fallback table: modded action id → native GU animation id  (INI, per mod)
        ↓
[what leaves the wire] = a native animation everyone can render
```

Damage is untouched: it already flows through the port's native lag compensation
(client-reported damage), so your hits register regardless of what others have installed.

## What others see

| Without MHGU-Compat | With MHGU-Compat (only on your side) |
|---|---|
| Hunter slides on the ground / frozen pose / invisible weapon | Hunter performs the **closest native GU move** (e.g., a normal jump attack instead of Wilds helm breaker) |

They still won't see the modded animation itself — that requires them to install the mod.
This plugin is about **never looking broken in public hubs**.

## Status: PROTOTYPE

This repository currently provides the design, the mapping-table format, integration
notes and plugin skeleton. The remaining work is reverse-engineering the exact
hunter-state encoder address in MHGURecomp / gu-native and wiring the hooks.

- [x] Design & one-sided approach
- [x] Mapping table format (`mappings/*.ini`)
- [x] Netcode research notes (`docs/NETCODE-NOTES.md`)
- [x] Plugin skeleton (`src/`)
- [x] **Motion logger diagnostic plugin** — built, in `tools/motionlog/`: capture native motion ids by playing each move once (see its README)
- [ ] Locate hunter-action sync encoder in MHGURecomp
- [ ] Locate hunter-action sync encoder in gu-native
- [ ] Wire hooks + fallback rewrite
- [ ] First mapping tables from mod authors (LS Wilds, MHWI IG, World GL, SA Overhaul)
- [ ] Auto-disable when playing solo (no peers in hub)

## Related

- Feature request: [morerokk/MHGURecomp#498](https://github.com/morerokk/MHGURecomp/issues/498) ·
  [khorne-hub/gu-native#332](https://github.com/khorne-hub/gu-native/issues/332)
- Reference implementations that inspired this:
  - MHWI Insect Glaive mod v62+ — `[IG visual net]` peer protocol (action id + frame + playback speed + facing)
  - `mhgu.wilds_ig_art` manifest — first `network` field in a mod manifest
  - morerokk's Lag Compensation plugin — network presence-detection pattern

## Install (once available)

NRO goes to `romfs/nativeNX/plugins/mhgu_compat.nro` (Recomp / gu-native mod folder),
config and mappings in the same mod folder. No other player needs anything.

## Contributing a mapping

Open a PR adding/modifying an INI under `mappings/` (see `docs/MAPPING-FORMAT.md`).
If you are a moveset mod author, your input decides the fallback for each of your
actions — a single line per move.
