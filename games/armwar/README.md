# Armored Warriors Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Armored Warriors; the [main page](../../README.md) says how to download
> and play.

An unofficial native PC port of the arcade game *Armored Warriors* (Capcom, 1994, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: a mech beat-'em-up for up to three players on the
board, and four in the port.

> **Early.** The game's code is translated and it plays through its stages in made-up play with four players, but
> nobody has played it by hand yet and it has few features of its own so far. Expect rough edges.

**No game files are included.** You need your own copy of the game: the arcade ROM set `armwar` (Europe, 941024) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Armored Warriors* is a trademark of its
owners.

![The title for four on one chute: up to four players](../../docs/screenshots/armwar/four-players-title.png)

![Four players: Blodia, Reptos, Guldin and Fordy in one fight](../../docs/screenshots/armwar/four-players.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program; what the program expects of the board is code written for this project, not an emulator.

- **Four players.** The board's own program has a fourth player, never switched on by any of the board's settings:
  its mech, its panel at the top of the screen, its controls and its Start button. The Board page's **Players**
  setting chooses "Four, one chute" or "Four, a chute each" (or two, or three, or as the board is set), and the port
  fills in what the program left out for the fourth: the enemies' choice of whom to go for, the scenes' places for
  the players to walk to, the stages' waits for every player, the bonus counts, the ending. Everything on the screen
  is laid out for four columns: each panel with "1P" to "4P" and the score on top, the portrait below with the name,
  lives and life bar beside it; the weapon line at the bottom with a short name ("VUL 26/40"). The four meet the
  enemies three would.
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called **Attack**, **Jump** and **Weapon**.
- **The board's settings** on the Board page, as its test menu has them: players and coin chutes, difficulty
  (0-7), extend, lives (at the start and after a continue), continue and demo sound; each as the board is set unless
  chosen.
- **Free play**: Start works without a coin (off unless chosen): the credits are kept up, as the collection's other
  beat-'em-ups have it.
- **Start at stage**: a new game starts at the beginning of any of stages 1-7.
- **Cheats**: infinite health, infinite lives, infinite time (the stage's clock stands still).
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game's pieces are named in `songs.txt` (each stage's music, the bosses', the briefing, continue, the ending).
- `play-armwar-4p.cmd` (Windows, in the repository's top folder) starts it with four players on one keyboard
  (`armwar-4p-settings.ini`: WASD, the arrows, IJKL and the keypad).

## Not done yet

- The bonus count with a column per player (after some of the stages' sections) is laid out for four, but it has not
  been seen with four yet; the fourth's column is drawn at once rather than counted up, and it does not count for the
  "WIN".
- No viewers (stage, model) or score attack yet; the music is named by where it plays, not by listening, and a few
  pieces are not placed.

[PROGRESS.md](PROGRESS.md) has how it was made and what is known of the game's memory.
