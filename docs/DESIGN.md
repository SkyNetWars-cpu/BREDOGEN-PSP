# Visual and audio design

## Visual language
The application is a damaged receiver in deep space:
- near-black full-screen framebuffer;
- custom 5x7 Cyrillic bitmap glyphs, scaled for PSP readability;
- sparse grey-blue star noise;
- violet signal-desynchronization flashes;
- occasional corrupted glyphs;
- no conventional title menu or permanent HUD.

The renderer writes to the PSP EDRAM framebuffer using the 8888 display format. It decodes UTF-8 code points and maps lowercase Russian letters to uppercase bitmap glyphs. The font covers the Russian alphabet; punctuation used by the corpus is drawn separately.

## Runtime behavior
Generation begins immediately. A second-order Markov chain selects continuations based on the previous two tokens and backs off to a first-order transition if a pair has no observed continuation. `START` exits, `CROSS` toggles voice, and `SQUARE` toggles visual corruption.

## Voice
The application plays locally stored mono 16-bit 44.1 kHz PCM samples. The desktop build script uses eSpeak NG `ru+m3` to synthesize one clip per distinct corpus token. The runtime and sample builder share token cleanup, UTF-8 byte truncation, and case-sensitive FNV-1a hashing. This avoids missing clips caused by case or token-normalization mismatches.

This voice is an offline synthetic substitute, not Acapela/Nikolai. Missing word samples are skipped while text generation continues.

## Build and packaging
GitHub Actions:
1. validates the UTF-8 corpus and Python scripts;
2. builds `EBOOT.PBP` inside `pspdev/pspdev:latest`;
3. installs eSpeak NG and generates the offline voice bank;
4. packages the EBOOT, corpus, and voice samples into a PSP-ready folder artifact.

## Known limitations
- The font is compact and intentionally stylized; it is not a full Unicode font.
- Audio playback is synchronous. `START` is checked between PCM chunks and cannot interrupt an individual blocking audio call.
- The eSpeak NG voice differs from the requested Acapela/Nikolai voice.
- CI compilation is verified; PSP hardware and emulator behavior still require runtime testing.
