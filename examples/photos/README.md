# Clean up grainy photos

Photos taken in the dark are full of grain. Take several photos of the same
scene, and `clean.swa` mixes them into one clean photo. The grain is different
in every shot, so it averages out. The scene stays the same, so it remains.
Phones and astronomers use the same trick.

The array maths does the mixing, 4096 numbers at a time:

```
total := total + piece;
let average [4096]int := (total + count / 2) / count;
```

Adding `count / 2` first rounds to the nearest number instead of always down.

## Use it on your own photos

1. Put your phone on something steady and take 4 to 16 photos of the same
   scene. Nothing should move between shots.
2. Turn them into PPM files, a simple format that stores three numbers (red,
   green, blue) for every dot. With ImageMagick:

   ```
   magick mogrify -auto-orient -format ppm -depth 8 *.jpg
   ```
3. Build the program and give it the list of photos:

   ```
   swa build examples/photos/clean.swa -o clean --release
   ls *.ppm | ./clean
   ```
4. The result is `clean.ppm`. Turn it back into a JPEG:

   ```
   magick clean.ppm clean.jpg
   ```

Move `clean.ppm` away before running it again, or `ls *.ppm` will include it.

## Limits

- 2 to 64 photos, all the same size, with 8 bits per colour.
- The photos must line up. The program does not correct a camera that moved.
