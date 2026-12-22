#!/usr/bin/env python3
"""Fast sanity checks for the bundled Russian Markov corpus."""
import pathlib

path = pathlib.Path("data/corpus_ru.txt")
raw = path.read_bytes()
text = raw.decode("utf-8")
lines = [line.strip() for line in text.splitlines() if line.strip()]
words = text.split()
unique = {word for word in words}

if len(lines) < 150 or len(words) < 1500:
    raise SystemExit(f"Corpus too small: {len(lines)} lines, {len(words)} tokens")
if "\ufffd" in text:
    raise SystemExit("Replacement character found: possible encoding damage")
if len(unique) < 300:
    raise SystemExit(f"Corpus diversity too low: {len(unique)} unique raw tokens")
if not any("\u0400" <= ch <= "\u04ff" for ch in text):
    raise SystemExit("No Cyrillic characters found")
print(f"OK: UTF-8 corpus, {len(lines)} non-empty lines, {len(words)} tokens, {len(unique)} unique raw tokens")
