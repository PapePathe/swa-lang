# Pong with raylib

A small game that calls [raylib](https://www.raylib.com), a C library, through
`dep`.

```sh
./examples/raylib/setup.sh
swa run examples/raylib/pong.swa
```

`setup.sh` downloads raylib 5.5 for Linux on x86_64 into `vendor`, which git
ignores.

| Key | Does |
|---|---|
| up, down | move the green paddle |
| space | play again when the game is over |
| escape | close the window |

The first to 5 points wins. The ball gets faster at each hit, and where it
touches the paddle changes its direction.

To build the game, and keep it next to the library:

```sh
cd examples/raylib
swa build pong.swa --release
./pong
```

The program finds raylib in the `vendor` folder next to it, so copy both to
move the game.

## Files

- `raylib.swa` declares the raylib functions that the game uses. They are called
  by their own names, such as `DrawText`. Constants and functions written in Swa
  need the module: `raylib::KEY_UP`, `raylib::color(255, 0, 0, 255)`.
- `rules.swa` is the game without a window: the ball, the paddles and the score.
  The speeds and sizes are at the top. `swa test examples/raylib/rules.swa` does
  not need raylib.
- `pong.swa` reads the keyboard and draws.

raylib functions that take or return a struct by value, such as `DrawTexture` or
`GetMousePosition`, cannot be declared yet. A `Color` works as an `int` because
it is four bytes.
