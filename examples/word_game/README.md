# Trouve le mot

A French word game for children, with letters on toy blocks. It uses
[raylib](https://www.raylib.com), a C library.

```sh
./examples/word_game/setup.sh
swa run examples/word_game/words.swa
```

`setup.sh` downloads raylib 5.5 for Linux on x86_64 into `vendor`, which git
ignores. It also downloads [Andika](https://software.sil.org/andika/), a free
font made for children who learn to read.

## How to play

The letters of a French word are mixed up, and the player puts them back in
order. It is made for a child of about 7: there is no clock and no way to lose.

| Input | Does |
|---|---|
| click on a letter, or type it | put it in the next box |
| click on a level | start it |
| click on the arrow | go back to the menu |
| click, or space | go back to the menu at the end |
| escape | close the window |

The menu has six levels, each with a theme: greetings, friends, family, school,
animals and food. The seventh, Surprise, mixes 225 usual words. A level has 8
words chosen at random, the shortest first, and a finished level gets a star in
the menu.

The stars of the menu are kept in `~/.local/share/swa-words/stars.txt`, or in
`$XDG_DATA_HOME/swa-words/stars.txt` when it is set. Delete the file to start
again without stars.

É and E are two different letters, and Œ is a single one. On a keyboard without
them, typing E picks É when no E is left, and typing O picks Œ in the same way.
A click always works.

A wrong letter turns orange and stays where it is. After three mistakes on the
same letter, the right one turns green and wiggles. Each word gives a star and
some confetti, and the next word comes by itself.

To change the words, edit `word_lists.swa`: capital letters, with their accents,
from 3 to 7 letters. A theme has 15 words. In the lists of Surprise, avoid words
whose letters also make another one, such as CHIEN and NICHE, and change the
count, such as `WORDS_OF_3`, when you add a word.

## Files

- `word_lists.swa` has the levels and their words.
- `word_rules.swa` is the word game without a window: choosing and mixing the
  words, the mistakes and the stars. `swa test examples/word_game/word_rules.swa`
  does not need raylib.
- `spelling.swa` counts and finds letters in words with accents.
- `progress.swa` keeps the stars of the menu in a file.
- `menu.swa` knows where the buttons of the levels are.
- `confetti.swa` moves the pieces of confetti, also without a window.
- `blocks.swa` draws the letters as toy blocks and makes them spin.
- `font.swa` loads the letters of Andika and draws text with them.
- `words.swa` reads the mouse and the keyboard, and draws the word game.
