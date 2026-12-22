# ATS Mini Dev FT8 UI reference snapshot

This folder preserves the ATS Mini Dev FT8 UI and Amberwave presentation sources byte-for-byte for the Mini_OS port.

- Reference repository: firetvstick2k2-afk/ats-mini-dev
- Reference branch: development
- Reference commit: f018c5181657a5199d897a88bc505a9ba48509d3
- These files are a design/behavior reference only and are intentionally outside `src/`; they are not compiled by the Mini_OS sketch.
- Active Mini_OS UI integration must use Mini_OS `DisplayDriver`, `RadioCore`, `EncoderInput`, `SettingsStore`, and `FileManager` interfaces. Do not copy ATS global hardware/menu APIs blindly.
- Both ATS presentations are retained: main FTX UI and Amberwave map/waterfall/log layout.
- Source Blob SHAs and path mapping are recorded in `docs/FT8_PORT_STATUS.md`.

No ATS source repository files were modified.
