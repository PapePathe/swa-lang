# Pong with raylib

A small game that uses the `raylib` module of the standard library. Install
[raylib](https://www.raylib.com) 5.5 or newer first, for example with
`sudo pacman -S raylib`.

```sh
swa run examples/pong/pong.swa
```

| Key | Does |
|---|---|
| up, down | move the green paddle |
| space | play again when the game is over |
| escape | close the window |

The first to 5 points wins. The ball gets faster at each hit, and where it
touches the paddle changes its direction.

To build the game:

```sh
swa build examples/pong/pong.swa --release
```

## Files

- `rules.swa` is the game without a window: the ball, the paddles and the score.
  The speeds and sizes are at the top. `swa test examples/pong/rules.swa` does
  not need raylib.
- `pong.swa` reads the keyboard and draws.

A program declares the raylib functions that it calls in a `dep "raylib"` block,
as at the top of `pong.swa`, and calls them by their own names, such as
`DrawCircle`. Their declarations are in `std/raylib.swa`, ready to copy. The
constants and functions written in Swa need the module: `raylib::KEY_UP`,
`raylib::color(255, 0, 0, 255)`.

raylib functions that take or return a struct by value, such as `DrawTexture` or
`GetMousePosition`, cannot be declared yet. A `Color` works as an `int` because
it is four bytes.
