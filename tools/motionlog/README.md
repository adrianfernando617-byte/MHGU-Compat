# MHGU-Compat Motion Logger

Diagnostic Forge plugin that logs every **motion play** the game (or any moveset
mod) performs, as `[mhgu-compat] motion pl=... cls=... wep=... id=... frame=...
rate=...` lines in the port's log. It is how the community fills the **native
motion id column** of the MHGU-Compat fallback tables — you play each native
move once, the log names its id.

Built from the hook pattern of the MHWI Insect Glaive mod (MIT, same address,
same original-word check), trimmed to a single hook with zero gameplay changes.

## Install

**MHGU Recomp (Windows/Linux):**
1. Create `mods/MHGU-MotionLog/` next to `mhgurecomp.exe`
2. Inside it, create `romfs/nativeNX/plugins/`
3. Copy `mhgu_motionlog.nro` there
4. Enable the mod in the Recomp mod menu, restart the game

**gu-native (Android/PC):** import the same folder through the mod import
screen (Forge plugins supported), restart.

Runs alongside all weapon mods — Forge chains hooks; if another plugin already
hooked the same function, the original-word check accepts the trampoline state.

## Capture session (Insect Glaive native table)

GU only lets you draw your weapon during quests — never in hubs — so the
whole capture happens inside ONE easy Village quest (Great Maccau works well).

1. Post the quest, equip the Insect Glaive
2. Ground: draw, full X/A combo, spin, kinsect mark/fire/retrieve, all three
   extract colors, all three Hunter Arts
3. Aerial: vault, every aerial attack, air dodges, mount finisher
4. Quest result doesn't matter (complete or fail — the log is the same)
5. Close the game, open `log.txt` next to the executable (gu-native: next to
   `MHGU.exe`), filter `[mhgu-compat] motion`
4. Send the filtered lines (or the whole log) to the MHGU-Compat maintainers —
   or paste them into a new issue at
   https://github.com/adrianfernando617-byte/MHGU-Compat/issues

One line per play: the first time you do a move you'll usually see its id
appear; repeat a move to confirm (same id repeats).

## Build from source

```bash
pip install ziglang==0.13.0 pyelftools   # or system zig + LLVM lld
LLVM_LLD=$(which ld.lld) python3 build.py
```

Produces `mhgu_motionlog.nro` (AArch32 Forge NRO). No game files are used or
required at build time.

## Safety

The hook only **reads** motion arguments and writes log lines; gameplay values
are untouched, and the original motion function always runs. `forge_onInit`
refuses to install when the game code at the hook address doesn't match the
expected 1.4.0 word (Build ID `FB08F1D2...`), so it is inert on other versions.
