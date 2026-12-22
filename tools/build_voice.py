#!/usr/bin/env python3
"""Build a local Russian word-sample bank using eSpeak NG (desktop preparation step)."""
import argparse, os, re, shutil, struct, subprocess, tempfile, wave

def clean(token):
    # Runtime truncates to a UTF-8 boundary before applying cleanToken().
    raw = token.encode("utf-8")
    if len(raw) > 47:
        token = raw[:47].decode("utf-8", errors="ignore")
    while token and token[-1] in ('.', ',', '!', '?', ':', ';', '"', ' ', ')', ']'):
        token = token[:-1]
    while token and token[0] in ('(', '"', '['):
        token = token[1:]
    return token

def fnv1a(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h

def convert_wav(src, dst, target_rate=44100):
    with wave.open(src, "rb") as w:
        channels, width, rate, frames = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(frames)
    if width != 2:
        raise RuntimeError("Expected 16-bit eSpeak WAV output")
    vals = struct.unpack("<" + "h" * (len(raw)//2), raw)
    if channels > 1:
        vals = [sum(vals[i:i+channels])//channels for i in range(0, len(vals), channels)]
    if rate != target_rate and vals:
        out_len = max(1, int(len(vals)*target_rate/rate))
        resampled=[]
        for i in range(out_len):
            pos=i*rate/target_rate
            a=min(int(pos),len(vals)-1); b=min(a+1,len(vals)-1); frac=pos-a
            resampled.append(int(vals[a]*(1-frac)+vals[b]*frac))
        vals=resampled
    with open(dst,"wb") as f:
        f.write(struct.pack("<"+"h"*len(vals), *vals))

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--corpus", required=True)
    ap.add_argument("--output", required=True)
    ap.add_argument("--voice", default="ru+m3")
    ap.add_argument("--speed", type=int, default=105)
    args=ap.parse_args()
    exe=shutil.which("espeak-ng")
    if not exe: raise SystemExit("eSpeak NG not found. Install it and add espeak-ng to PATH.")
    text=open(args.corpus,encoding="utf-8").read()
    words=sorted({clean(x) for x in re.findall(r"[^\s]+",text) if clean(x)}, key=str.lower)
    os.makedirs(args.output,exist_ok=True)
    manifest=[]
    with tempfile.TemporaryDirectory() as td:
        for i,word in enumerate(words,1):
            wav=os.path.join(td,"word.wav")
            subprocess.run([exe,"-v",args.voice,"-s",str(args.speed),"-w",wav,word],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
            h=fnv1a(word.encode("utf-8"))
            name=f"w{h:08X}.pcm"
            convert_wav(wav,os.path.join(args.output,name))
            manifest.append(f"{name}\t{word}")
            if i%100==0: print(f"Rendered {i}/{len(words)} words")
    with open(os.path.join(args.output,"index.tsv"),"w",encoding="utf-8") as f:
        f.write("\n".join(manifest)+"\n")
    print(f"Done: {len(words)} Russian word samples in {args.output}")

if __name__=="__main__": main()
