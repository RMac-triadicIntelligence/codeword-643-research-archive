"""Rebuild the two derived public inputs and validate all three complete word lists."""
import json
from pathlib import Path
from codebook import read_words, check

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"
removed = set(int(x, 16) for x in "A8333726 FC23D114 C98F1CB0 8159AF86 9239C395 174781F2".split())
added = [int(x, 16) for x in "EA8F1198 CB86A4B4 7A20D197 5258A799 DE6BC404 2AB73360 1361A9DC AB52A706 0351CFB2".split()]
words = {n:read_words(DATA / f"seed{n}.hex", 32) for n in (630,633,640)}
if not removed.issubset(words[630]) or [w for w in words[630] if w not in removed] + added != words[633]:
    raise ValueError("633 construction disagrees with published patch")
if read_words(DATA / "a32.12.15.640H", 32) != words[640]:
    raise ValueError("640 construction disagrees with raw public seed")
print(json.dumps({n:check(ws, 32, 12, 15, n) for n,ws in words.items()}, indent=2))
