#!/usr/bin/env python3
"""Validate that every corpus token has a non-empty PCM sample."""
import pathlib
import sys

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
    value = 2166136261
    for byte in data:
        value = ((value ^ byte) * 16777619) & 0xFFFFFFFF
    return value

corpus = pathlib.Path("data/corpus_ru.txt").read_text(encoding="utf-8")
words = {clean(word) for word in corpus.split() if clean(word)}
voice = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "data/voice")
missing = []
for word in sorted(words):
    name = f"w{fnv1a(word.encode('utf-8')):08X}.pcm"
    path = voice / name
    if not path.is_file() or path.stat().st_size == 0 or path.stat().st_size % 2:
        missing.append((word, name))
if missing:
    for word, name in missing[:20]:
        print(f"MISSING/INVALID: {word!r} -> {name}")
    raise SystemExit(f"Voice bank incomplete: {len(missing)} of {len(words)} tokens")
print(f"OK: {len(words)} corpus tokens have valid PCM samples")
