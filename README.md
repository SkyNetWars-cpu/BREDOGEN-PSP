# BREDOGEN-PSP

An endless Russian-language absurdist text generator and offline voice toy for PlayStation Portable.

## Runtime

- Starts generating immediately after launch and continues until `START`.
- Uses a second-order Markov chain with first-order fallback.
- Includes a custom 5x7 Cyrillic bitmap font rendered directly to the PSP framebuffer; Russian text no longer depends on the ASCII debug console.
- Near-black space display with sparse stars, violet signal glitches, and occasional text corruption.
- Speaks words from a local eSpeak NG Russian male sample bank. Playback is fully offline.
- `CROSS` toggles voice; `SQUARE` toggles visual glitches.

## Build and install

The GitHub Actions workflow builds `EBOOT.PBP` with the official `pspdev/pspdev:latest` Docker image, generates the Russian word bank using eSpeak NG, and packages a complete install folder.

Download the latest **BREDOGEN-PSP-install** artifact from the repository's Actions run. Extract the `BREDOGEN` folder to:

```
ms0:/PSP/GAME/
```

The resulting layout must be:

```
ms0:/PSP/GAME/BREDOGEN/EBOOT.PBP
ms0:/PSP/GAME/BREDOGEN/data/corpus_ru.txt
ms0:/PSP/GAME/BREDOGEN/data/voice/index.tsv
ms0:/PSP/GAME/BREDOGEN/data/voice/wXXXXXXXX.pcm
```

To build locally, install PSPSDK and run `make`. Generate the voice bank on a desktop with eSpeak NG:

```sh
python3 tools/build_voice.py --corpus data/corpus_ru.txt --output data/voice
```

## Voice notes

The PSP has no built-in general Russian TTS engine. The project generates mono 16-bit 44.1 kHz word samples on a desktop and plays them locally on the PSP. The current voice is eSpeak NG `ru+m3`; it is synthetic and is not Acapela/Nikolai.

The sample builder preserves the exact UTF-8 spelling and byte limit used by the PSP runtime so uppercase and lowercase words resolve to their own correct sample hashes.

## Controls

- `START`: exit
- `CROSS`: voice on/off
- `SQUARE`: glitch effects on/off

## Verification status

The PSPSDK build has completed successfully in GitHub Actions and produced an `EBOOT.PBP` artifact. The full installation package now also generates the offline voice bank in CI. Hardware and emulator runtime testing have not yet been performed.
