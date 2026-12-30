# Release Notes — global-chatter (Fixed)

## What's Fixed / New in This Release

- **Uppercase `LONG` String-Literal Corruption:** Fixed `"TLC: Action #%d too LONG!"` → `"TLC: Action #%d too long!"` in `src/RIFCHAT.C`.

## DOS vs NT Compatibility

- Unified `#ifdef GCWINNT` `src/` builds for both DOS (MajorBBS 6.2 / WG2) and NT (Worldgroup 3.x).
- Frozen `byte-exact` tag preserves the original unmodified shipping binaries.
