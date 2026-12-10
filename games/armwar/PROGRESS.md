# Armored Warriors: progress

## The port (2026-12-09)

- `game.cfg` from the set `armwar` (Europe 941024), its parent: the program in eight files, the graphics as the other
  CPS-2 games have them, the sound program in two (`pwg.01`, `pwg.02`). `make GAME=armwar` twice and
  `make GAME=armwar explore`: 5,500 entries, 192,000 instructions; the last code is at 0EC4C2.
- The game keeps its variables at A5 = FF8000. Its controls are read at 000C26 into A5+B8-BB (players 1-4: 804000 and
  804010, both bytes of each), the previous frame's at BC-BF.

## The board's settings (2026-12-09)

The settings memory's record (A5-3980; the factory's at 0EBFEE) is copied by 0EA802 into the game's: +0 coin (E4),
+1 continue (D3), +2 monitor (D1), +3 demo sound (D5), +4 sound mode (E5), +5 difficulty (E7), +6 chuter mode (E6),
+7 extend (E8), +8 lives (E9), +9 language (EE). 0012BE (000EE8, the board's start) works out the rest. The Board page
puts its choices into those bytes at 000EE8, so the game takes them as from the board; the settings memory and the test
menu are left alone. The chuter mode's seven are two or three players, one to three chutes, one credit count for all or
one each (2 and 6). Free play keeps the credits up (as dino and avsp do): the game's own (coin setting 0x11, A5+D4)
still shows "INSERT COIN" in the empty panels and stays in the attract show.

## Four players (2026-12-09)

The program has four player records of 0x1C0 (A5+158A, 174A, 190A, 1ACA), reads the fourth's controls, joins it on
Start 4 and draws its panel at the top, all by the player count A5+D6 (0 two, 1 three, 2 four: the start of a game at
0018A0 has a part for each, 0018B6, 00198A, 001AA0). 0012BE sets D6 from the cabinet setting A5+E6 (0-6, the table at
0013EC), which only ever gives 0 or 1; game.cpp puts in the Board page's choice after it (000EEC).

What it lacks for the fourth, in src/four.cpp (none of it does anything with two or three):
- The count of players in the game (A5+1DF, 0-4) indexes tables with entries for 0-3 (88 places: the waves, how hard
  the enemies are, the stage's bonus layout). Each read is taken as three with four in. Who is in, A5+1DE (a bit
  each), has tables of 16 and needs nothing.
- The players are moved in two passes each frame: 00D0A2 for those whose +A8 is 0, all four, and 00D194 for those
  whose +A8 is set, only three. Without the fourth's part a scene's walk-in waited for it for ever.
- Routines that look at the players one by one (an object waiting for one near it, enemies looking for one in front
  or past a place, how many are in a part of the screen, who has the least of +54): the fourth after the third.
- Two loops of three (068DAA, 0A44C0), two random choices of whom to go for (096444, 0AD632), the ending's count of
  continues (+193, 03D270 and 03DC70), the button code before a stage (003C5C), an enemy that sends an attack at each
  player by its health (0E4022: one for the fourth too, from the first's place).
- The mission's bonus (VITALITY, BULLET, CRUSHED: 039868, 039978) has four's layout, 12 columns apart: the counts
  that chose it (03986E, 03997E) are left as four.
- The bonus count with a column per player (037B5C: layouts for one to three, by A5+1DF; src/four_tally.cpp): three's
  columns are 16 apart, each written out with its own places; with four each place is moved 4k + 2 columns left
  (30 places, 0382EA on) and the fourth's column drawn as the third's 12 further on, with the game's routines
  (038946, 03896C, 0389E4, 005826), its bonus put in its score at once and the "PERFECT" 20000 given to it (038704).
  Not seen on the screen with four yet: made-up play has not reached it since.
- The panels at the top (src/four_panels.cpp): with four the program puts them 12 columns apart (00C914) and has short
  names for them ("BL x1"), but draws the rest for 16: the "1P-" (008E20) over the score's first digits, the life bar
  (0080E6, 008188) eleven tiles long into the next panel and the fourth's off the picture, the full name (008D86) over
  the next portrait, the low-health flash (008284) over 16 columns and its colours put back (0082F0) over the score.
  With four (a layout of the port's own): a small "1P" above the portrait (columns 1-2), the score beside it (columns
  5-11), the portrait a row lower (0080B8), the full name beside it (008D98: columns 4-9) with the lives' "x1" after
  it, and the bar under the name (columns 4-11), the colours put back (0082F0, 00832C) to match. The portrait's
  art is 28 pixels of its 32, so the name and bar are 4 pixels from it. The bar's rounded start is the port's own: the
  program's left end (055A, its right one 0579 mirrored) is drawn in its tile's right half, 8 pixels from the portrait,
  so two blank tiles beside the bar's (057C, 057F, which nothing draws) are given the end in their left half and the
  bar's start after it, empty and full; then six tiles and the end (the health's 80 over 52 steps).
- Under each panel, what a player hit or took (00A248): a picture (columns 0-2) and its name from column 3 (00A2F0,
  to its "/"). Sixteen columns had room for the longest (12); with four, nine: the ten longer (LASER CANNON,
  EXTINGUISHER...) ran over the next panel's picture and its name's first letter ("ARLOCK"). With four they are
  shortened as the game shortens its own ("L CANNON", "FIRE EXT"), and no name goes past its panel. The line's
  clearing (00A35C: 16 columns of two rows) cleared the next panel's picture and first letter too ("ELMET"): 12.
  "DESTOROY" is the game's own picture, not text.
- The weapon line at the bottom (008494): icon (columns 0-2), name (3-9), ammo (10-11), and for a weapon with a most
  (+158 bit 2) a "/" and the most in 12-14: with four, over the next panel's icon. With four the name is three letters
  (VUL, GUI, NAP, LSR, FLM, BMB, MSL) and the ammo, "/" and most three columns left (7-8, 9, 10-11). The "BULLET" in
  the line's top row from column 3 (a spare magazine held: 008542, erased at 00858C after every redraw) would be over
  them: with four it is "BLT", over the name's three letters. The line's clearing (0085EE, 16 columns) cleared the
  next panel's icon: 12; and a notice of 11 tiles from column 2 (008564, 0085A8) starts at column 1.
- A player out (game over, the name entry, "JOIN IN"): the panel cleared over 16 columns (01C9B0), the next
  panel's portrait and label with it: 12 with four. The name entry (its place in the panel) and "JOIN IN" (01C97C,
  from column 1) fit 12; the entry and the best players' table take the fourth's like the others'.
- A scene's spots (009882, 009FFC): where each player walks to, from a table with one's, two's, three's and four's
  spots. Of the 72 tables four have three's and zeros for four (12BF30, stage 1's transceiver; 12C908, 12C930,
  12C958): all four walked off the picture to the corner of the stage and the scene's talk waited for them. With four
  and no spots: three's for the first three, the fourth in the lane below them, in the middle (SpotFour). 12 tables
  are zeros for every count (not used, or placed some other way).
- The arrow over a player who comes back in after a continue (0E167A, an object made at 008D2A): its frame from the
  list at 230D34 by the player (1P, 2P, 3P: pictures 546C, 546E, 5470), whose fourth offset is 0, so the list itself
  was taken as a frame and the first's "1P" came after it. The board has a "4P" (5472) that nothing names: with four
  it is the fourth's.
- The enemy at 0E3DE8 with one or two in (0E3E00, 0E3EB6) looked at the first three only: a fourth left in alone, or
  as one of two, was never gone for. With four the fourth takes the third's place where the third is not in.
- 03742A adds up the health of those in of the first three against marks for their number (037466: low 00DD14,
  high 00DD1C): with four the fourth's too, against 20/10E (the table's steps carried on).
- Looked over and left: the play time counted for three (000C52, A5+226-22E: bookkeeping, nothing reads it in play);
  the difficulty by continues (00DC4C, three's continues); 0E515A-0E5298 (a scene's choice by who is in and their
  mechs, for three: with four it takes the first three's); 0828DC (an enemy's choice of whom among the first three,
  with a count kept in +E8 that a fourth would not fit).
- A coin chute each (cabinet setting 6): the fourth's count (A5+61) and coin record (A5+A6) are there, but the coins
  were counted for three (001658), the service credit given to three (001828) and the credits shown for three
  (00594E, whose fourth layout, four counts 12 columns apart, nothing chose). With four: all of them for four.
- The four players' start screen (00F85A) goes by A5+D7 (0: four panels with their own credits; else the title and
  one count), which the table at 0013EC gives the other way round for four (0 for one chute, 2 for a chute each):
  put as the credits are after 0012BE.
- The board's second input port has a six-button game's kicks on players 3 and 4's lines (machine.cpp): a kick held
  read as player 3 holding up and down at once, which runs the game off its table of directions (0200EE) to an odd
  address. game.cpp drops the kicks, which the game does not use.
- Game over and the best players' table with four: played to the end with no credits (`--state-save` once all four
  were in, then `--state-load` with the credits poked to 0, one life, no continue), each player out in turn.
- Found by made-up play with four (`--auto SEED:600:4`, `board_player_mode=5`): six seeds for 150,000 frames each,
  through the later stages; a hang or a crash looked for with `CPS2RECOMP_PC_HISTORY`, `--watch-writes` and RAM dumps,
  and the listing searched for every place that names the third record and not the fourth, and for loops of three over
  the records.

## Start at stage, cheats, music (2026-12-09)

- The stage (A5+1D0, 0-7) and its part (1D1): a new game's opening clears them at 0196FE (019706 after it, once a
  game, with A5+1DA set), and the stages after are counted on at 0374FE. Start at stage puts the stage chosen there;
  7, begun so, goes on to the ending in seconds, so stages 1-7 are offered.
- Health: +52 (the bar's +54 follows it), its most +50 (80 for every mech); lives +159. The stage's clock ("TIME
  04:29") is A5-6198 (minutes) and -6197 (seconds, BCD), counted down at 00B176 when the frame count A5-6196 reaches
  0x3C (found from RAM a second apart); A5+20C-20F, which 000C78 counts the same way, is not used.
- The music: the sound program's table at 0x9006 (0x2DD songs, as Alien vs. Predator's). Named from made-up play with
  CPS2RECOMP_SOUNDTRACK_LOG beside the stage: from stage 1, from stages 5-7 to the ending, one player to a game over.

## Not done yet

- The bonus count with a column per player, laid out for four, not yet seen with four on the screen; the fourth's
  column is drawn at once, not counted up, and it does not count for the "WIN" (A5-45FB, for three).
- The difficulty by continues at 00DC4C counts three players' continues.
- No viewers (stage, model) or score attack. The music is named by where it plays, not by listening.
