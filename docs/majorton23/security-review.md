# Security review of this fork (28 December 2026)

Reviewed: every file NOVA reads from the card, every file it writes, the code taken from other forks, and what the
repository publishes. Tools: reading, fuzzing under the address and undefined-behaviour sanitizers, emulation of the
new firmware hooks. Nothing here was tested on a camera.

## Result

- **RAW files are never opened for writing.** JPEGs are changed only with "Film name in JPEG" on (off by default):
  empty Exif space and one length field. Picture data, the camera's Exif and the file size stay the same.
- No hostile code, network access or data collection was found in the work taken from other forks.
- The card payload writes no flash memory directly. Some camera settings, changed through the camera's own functions,
  are kept by the camera as if they were changed in its menu.

## Fixed in majorton23.14 (all but the last two were already in the base)

| Problem | Commit |
|---|---|
| A crafted `NOVALANG.BIN` could overwrite memory and run code | `f92db04` |
| Wrong offsets in `NOVALANG.BIN`, `THEME2UI.BIN`, `THEMEDCW.BIN` and LUT groups were trusted | `f92db04` |
| `NOVACSnn.BIN` was loaded into the camera's settings at start-up without asking | `1eeeada` |
| USB commands that call any address were in the release build | `1eeeada` |
| A crafted MP4 could hang the clip repair; a short write could leave a clip's index half moved | `9d26e0f` |
| `nova_card.py` did not back up `NOVA.SAV` | `5383003` |
| Film name: odd characters gave invalid XMP; the JPEG may still have been growing | `9d26e0f` |
| A huge `SHUTTER.WAV` could block NOVA; a crash on a write-protected card was not skipped | `1eeeada` |

## What remains

- NOVA runs with full access to the camera. Take `GX80LDR.BIN` and `NOVA1x.BIN` only from a source you trust.
- A region-unlocked camera, or one started in service mode, gives a USB computer access to its memory with or without NOVA.
- The clip repair (hidden LPCM quality) is not safe against a power cut while it writes.
- Firmware decoders, the installer and the desktop apps were not fuzzed.
- From majorton23.8 on, the Russian translation (52 KB) does not fit the free memory. NOVA stays in English then.

Check it yourself, from `developer/`: `python3 host/test_files.py out/NOVALUTS.BIN [NOVALANG.BIN]`.
