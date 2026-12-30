# Using your own C library

`shapes.c` is a small C library, and `main.swa` calls it.

Compile the library, then run the program:

```sh
cd examples/c_library
cc -shared -fPIC shapes.c -o libshapes.so
swa run main.swa
```

On macOS, name the library `libshapes.dylib`.

`swa test main.swa` runs the tests, and `swa build main.swa` makes an
executable. Keep the library next to the executable: it is needed each time the
program starts.

## How it works

```swa
dep "./shapes" {
  func add(a int, b int) int;
}
```

- The `/` in `"./shapes"` makes it a path, starting from the folder of the
  `.swa` file. Swa adds `lib` and `.so`. A name without a `/`, such as `"m"`, is
  a library installed on the system.
- Each function is declared with the same types as in C. Swa does not read the
  C code, so a wrong type is not reported.

| Swa | C |
|---|---|
| `int` | `int` |
| `float` | `float` |
| `byte` | `unsigned char` |
| `string` | `char *` |
| `*Rectangle` | `struct Rectangle *` |

A struct is given to C by address, with `&shape`. Its fields must be in the same
order as in C.
