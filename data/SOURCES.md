# Starting constructions and attribution

The benchmark uses binary words of length 32 and constant weight 15. A codebook is valid when its words are distinct and all pairwise Hamming distances are at least 12. A construction of size M establishes that A(32,12,15) is at least M. Certifying one construction and determining the maximum possible size are separate problems.

| File | Source and transformation |
|---|---|
| seed630.hex | Drake Stapleton’s 630-word construction, in the original word order. The normalized file contains eight uppercase hex digits per line and omits the original base header. [Public seed](https://aeb.win.tue.nl/codes/cwc/d12/a32.12.15.630H) |
| seed633.hex | Reconstructed from seed630.hex using the six removals and nine additions published by William Echols. Kept words retain the seed order; the nine published words are appended in publication order. [Original account and patch](https://echo.ls/dots-cwc/) |
| seed640.hex | Aleksander Allen’s 640-word construction normalized from the archived original a32.12.15.640H. seed640_provenance.json records its hashes and distance histogram. [Public seed](https://aeb.win.tue.nl/codes/cwc/d12/a32.12.15.640H) |

Brouwer’s table listed 640 at retrieval on December 5, 2026. The supplied screenshot reports a 641-word codebook. Its word list was unavailable to this workbench. No 641-word input was used. [Table](https://aeb.win.tue.nl/codes/Andw.html#d12)

The published edit from 630 to 633 is:

```
remove A8333726 FC23D114 C98F1CB0 8159AF86 9239C395 174781F2
add    EA8F1198 CB86A4B4 7A20D197 5258A799 DE6BC404 2AB73360 1361A9DC AB52A706 0351CFB2
```
