# The Punisher (Japan): progress

ROM set `punisherj`. Added 2026-12-04 (issue #593): [another version of that game](../punisher/PROGRESS.md), with its own program and the same sources.

## What is this game's own

- **The program is the USA one with data and code of its own.** Every variable the sources name is where the USA's is, and so is
  every place in the ROM but the panels' code and data (0AE076 to 0AEC9C in the USA's), 0x126 further on.
- **The program's files are whole words** (`board = cps1`), where the USA's are pairs of bytes.
- **Side art** is at its own frames: the introduction's words are Japanese and it is shorter.

## The checks (2026-12-04)

- `check`, `check-blocks`, `check-release` (40,000 frames of the ladder), `check-rollback`, `check-online`: ok.
- By hand: attract mode's three choices, the stage and model viewers, score attack, the USA's ladder movie, Side art.

## The character select and three players (2026-12-30)

- `check`, 7,300 frames of a game for three to its end (the continue screen, the game over) and 7,000 from stage 3: ok.
- Pads at random for 8,000 frames of a game for three, and again with `--rollback-test`: the same.
- Not run on this version: `check-online`, the later stages, the ending.

## Next

- Nobody has played it by hand yet.
