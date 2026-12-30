#include <stdio.h>

struct Rectangle {
  float width;
  float height;
};

int add(int a, int b) { return a + b; }

void greet(const char *name) {
  printf("Hello %s, this is C\n", name);
  fflush(stdout);
}

float area(const struct Rectangle *shape) {
  return shape->width * shape->height;
}

void grow(struct Rectangle *shape, float factor) {
  shape->width *= factor;
  shape->height *= factor;
}
