# BREDOGEN-PSP

An endless Russian-language Markov babble generator for PlayStation Portable.

## Current direction

- Starts generating immediately after launch; no title menu.
- Minimal black-space presentation with star noise, scanline-like flicker, text corruption and short signal dropouts.
- Markov chain text generation from the bundled Russian corpus.
- Offline voice playback assembled from locally generated Russian word samples.
- `START` exits the application. `CROSS` toggles voice; `SQUARE` toggles visual glitches.

## Build

Requires PSPSDK and its toolchain.

```sh
make
```

Copy the resulting `EBOOT.PBP` and the `data/` directory to:
`ms0:/PSP/GAME/BREDOGEN/`

## Voice pack

The PSP does not provide a general Russian text-to-speech engine. The project therefore uses an offline word-sample bank generated on a desktop with eSpeak NG:

```sh
python3 tools/build_voice.py --corpus data/corpus_ru.txt --output data/voice
```

Install eSpeak NG and make sure `espeak-ng` is on PATH first. The script produces mono 16-bit PCM samples and an index. The PSP app looks up each generated word by a stable hash and concatenates samples with pauses. This makes newly generated Markov sentences speakable without network access. The voice is intentionally synthetic; it is not the proprietary Acapela/Nikolai voice.

## Controls

- `START`: exit
- `CROSS`: voice on/off
- `SQUARE`: glitch effects on/off

## Status

This is the first source checkpoint. It is a real PSP homebrew source tree, not a claimed prebuilt EBOOT. Build and hardware/emulator verification are still pending until PSPSDK is available.
