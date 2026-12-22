# Visual and audio design

## Visual language
The screen represents a damaged receiver in deep space. It deliberately avoids conventional menus:
- near-black background;
- sparse grey star noise;
- one short blue-violet desynchronization flash every few generated lines;
- occasional character corruption while the line is drawn;
- no persistent panels, meters, or decorative HUD.

## Runtime behavior
The generator starts as soon as the app launches and continues until START is pressed. CROSS mutes/unmutes the voice. SQUARE toggles visual corruption.

## Voice
The app speaks generated words by concatenating local PCM samples. The sample bank is created on a desktop with eSpeak NG using a Russian voice. This is an intentionally synthetic fallback, not Acapela Nikolai. Missing word samples are silently skipped; text generation continues.

## Known first-checkpoint limitations
- The visual layer currently uses the PSPSDK debug text console; a custom GU renderer can replace it in a later pass.
- Audio playback and controller polling are synchronous; START is checked between PCM chunks and may not interrupt an individual blocking audio call.
- The sample-bank builder is desktop-side and requires eSpeak NG.
- No EBOOT build has been run yet; PSPSDK availability is required.
