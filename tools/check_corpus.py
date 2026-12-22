#!/usr/bin/env python3
import pathlib, sys
p=pathlib.Path("data/corpus_ru.txt")
raw=p.read_bytes()
text=raw.decode("utf-8")
lines=[x.strip() for x in text.splitlines() if x.strip()]
words=text.split()
if len(lines)<50 or len(words)<500:
    raise SystemExit(f"Corpus too small: {len(lines)} lines, {len(words)} tokens")
if "\ufffd" in text:
    raise SystemExit("Replacement character found: possible encoding damage")
print(f"OK: UTF-8 corpus, {len(lines)} non-empty lines, {len(words)} tokens")
