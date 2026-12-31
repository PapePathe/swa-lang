"use strict";

const assert = require("node:assert/strict");
const { test } = require("node:test");
const { readDialects } = require("../scripts/keywords");
const { highlight } = require("./tokenize");

test("english program", async () => {
  const program = `dialect:english;

start() int {
  let x int := 1;
  if x = 1 {
    print("ok");
  }
  return 0;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
let storage.type.variable
x variable.other
int support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
if keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
print support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
return keyword.control
0 constant.numeric`,
  );
});

test("french program", async () => {
  const program = `dialecte:french;

demarrer() entier {
  variable x entier := 1;
  si x = 1 {
    afficher("ok");
  }
  retourner 0;
}`;

  assert.equal(
    await highlight(program),
    `dialecte keyword.other.dialect
: punctuation.separator
french constant.language.dialect
; punctuation.terminator
demarrer entity.name.function.main
entier support.type.primitive
variable storage.type.variable
x variable.other
entier support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
si keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
afficher support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
retourner keyword.control
0 constant.numeric`,
  );
});

test("malinke program", async () => {
  const program = `kan:malinke;

daminen() jate {
  atö x jate := 1;
  ni x = 1 {
    yira("ok");
  }
  segin 0;
}`;

  assert.equal(
    await highlight(program),
    `kan keyword.other.dialect
: punctuation.separator
malinke constant.language.dialect
; punctuation.terminator
daminen entity.name.function.main
jate support.type.primitive
atö storage.type.variable
x variable.other
jate support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
ni keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
yira support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
segin keyword.control
0 constant.numeric`,
  );
});

test("soussou program", async () => {
  const program = `khuien:soussou;

sodé() konti {
  kouicé x konti := 1;
  xa x = 1 {
    masen("ok");
  }
  gbilen 0;
}`;

  assert.equal(
    await highlight(program),
    `khuien keyword.other.dialect
: punctuation.separator
soussou constant.language.dialect
; punctuation.terminator
sodé entity.name.function.main
konti support.type.primitive
kouicé storage.type.variable
x variable.other
konti support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
xa keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
masen support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
gbilen keyword.control
0 constant.numeric`,
  );
});

test("wolof program", async () => {
  const program = `làkk:wolof;

tàmbali() lëmm {
  dencukaay x lëmm := 1;
  sudee x = 1 {
    wone("ok");
  }
  delloo 0;
}`;

  assert.equal(
    await highlight(program),
    `làkk keyword.other.dialect
: punctuation.separator
wolof constant.language.dialect
; punctuation.terminator
tàmbali entity.name.function.main
lëmm support.type.primitive
dencukaay storage.type.variable
x variable.other
lëmm support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
sudee keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
wone support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
delloo keyword.control
0 constant.numeric`,
  );
});

test("igbo program", async () => {
  const program = `oluasusu:igbo;

mbido() onuogugu {
  ka x onuogugu := 1;
  oburu x = 1 {
    deputa("ok");
  }
  weghachi 0;
}`;

  assert.equal(
    await highlight(program),
    `oluasusu keyword.other.dialect
: punctuation.separator
igbo constant.language.dialect
; punctuation.terminator
mbido entity.name.function.main
onuogugu support.type.primitive
ka storage.type.variable
x variable.other
onuogugu support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
oburu keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
deputa support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
weghachi keyword.control
0 constant.numeric`,
  );
});

test("swahili program", async () => {
  const program = `lahaja:swahili;

anza() namba {
  acha x namba := 1;
  kama x = 1 {
    chapisha("ok");
  }
  rudisha 0;
}`;

  assert.equal(
    await highlight(program),
    `lahaja keyword.other.dialect
: punctuation.separator
swahili constant.language.dialect
; punctuation.terminator
anza entity.name.function.main
namba support.type.primitive
acha storage.type.variable
x variable.other
namba support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
kama keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
chapisha support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
rudisha keyword.control
0 constant.numeric`,
  );
});

test("yoruba program", async () => {
  const program = `èdè:yoruba;

bẹ̀rẹ̀() nọ́mbà {
  jẹ́ x nọ́mbà := 1;
  bí x = 1 {
    tẹ̀jáde("ok");
  }
  padà 0;
}`;

  assert.equal(
    await highlight(program),
    `èdè keyword.other.dialect
: punctuation.separator
yoruba constant.language.dialect
; punctuation.terminator
bẹ̀rẹ̀ entity.name.function.main
nọ́mbà support.type.primitive
jẹ́ storage.type.variable
x variable.other
nọ́mbà support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
bí keyword.control
x variable.other
= keyword.operator.comparison
1 constant.numeric
tẹ̀jáde support.function.builtin
" string.quoted.double
ok string.quoted.double
" string.quoted.double
padà keyword.control
0 constant.numeric`,
  );
});

test("a word of another dialect is an ordinary name", async () => {
  const program = `dialect:english;

start() int {
  let na int := 1;
  return na;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
let storage.type.variable
na variable.other
int support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
return keyword.control
na variable.other`,
  );
});

test("the same word is a keyword in its own dialect", async () => {
  const program = `lahaja:swahili;

anza() namba {
  acha x bool := kweli na uongo;
  rudisha 0;
}`;

  assert.equal(
    await highlight(program),
    `lahaja keyword.other.dialect
: punctuation.separator
swahili constant.language.dialect
; punctuation.terminator
anza entity.name.function.main
namba support.type.primitive
acha storage.type.variable
x variable.other
bool support.type.primitive
:= keyword.operator.assignment
kweli constant.language
na keyword.operator.wordlike
uongo constant.language
rudisha keyword.control
0 constant.numeric`,
  );
});

test("a keyword inside a longer name is not a keyword", async () => {
  const program = `dialecte:french;

demarrer() entier {
  variable siècle entier := 21;
  variable test_si entier := 1;
  retourner siècle;
}`;

  assert.equal(
    await highlight(program),
    `dialecte keyword.other.dialect
: punctuation.separator
french constant.language.dialect
; punctuation.terminator
demarrer entity.name.function.main
entier support.type.primitive
variable storage.type.variable
siècle variable.other
entier support.type.primitive
:= keyword.operator.assignment
21 constant.numeric
variable storage.type.variable
test_si variable.other
entier support.type.primitive
:= keyword.operator.assignment
1 constant.numeric
retourner keyword.control
siècle variable.other`,
  );
});

test("struct types and fields", async () => {
  const program = `dialect:english;

struct Point {
  x int,
  next *Point,
}

func move(point *Point) Point {
  return Point{x: point.x + 1};
}

start() int {
  let points [1]Point;
  let point Point := move(&points[0]);
  return 0;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
struct storage.type.struct
Point entity.name.type
x variable.other
int support.type.primitive
next variable.other
* keyword.operator.arithmetic
Point entity.name.type
func storage.type.function
move entity.name.function
point variable.other
* keyword.operator.arithmetic
Point entity.name.type
Point entity.name.type
return keyword.control
Point entity.name.type
x variable.other.property
point variable.other
x variable.other.property
+ keyword.operator.arithmetic
1 constant.numeric
start entity.name.function.main
int support.type.primitive
let storage.type.variable
points variable.other
1 constant.numeric
Point entity.name.type
let storage.type.variable
point variable.other
Point entity.name.type
:= keyword.operator.assignment
move entity.name.function
& keyword.operator.address
points variable.other
0 constant.numeric
return keyword.control
0 constant.numeric`,
  );
});

test("maps and lists of structs", async () => {
  const program = `dialect:english;

struct Point {
  x int,
}

func count(points []Point, names map[string]Point) int {
  return 0;
}

start() int {
  return 0;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
struct storage.type.struct
Point entity.name.type
x variable.other
int support.type.primitive
func storage.type.function
count entity.name.function
points variable.other
Point entity.name.type
names variable.other
map support.type.primitive
string support.type.primitive
Point entity.name.type
int support.type.primitive
return keyword.control
0 constant.numeric
start entity.name.function.main
int support.type.primitive
return keyword.control
0 constant.numeric`,
  );
});

test("a function returning several values", async () => {
  const program = `dialect:english;

struct Point {
  x int,
}

func find() (Point, error) {
  return Point{x: 1}, zero;
}

start() int {
  let point Point, err error := find();
  if err != zero {
    return 1;
  }
  return 0;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
struct storage.type.struct
Point entity.name.type
x variable.other
int support.type.primitive
func storage.type.function
find entity.name.function
Point entity.name.type
error support.type.primitive
return keyword.control
Point entity.name.type
x variable.other.property
1 constant.numeric
zero constant.language
start entity.name.function.main
int support.type.primitive
let storage.type.variable
point variable.other
Point entity.name.type
err variable.other
error support.type.primitive
:= keyword.operator.assignment
find entity.name.function
if keyword.control
err variable.other
!= keyword.operator.comparison
zero constant.language
return keyword.control
1 constant.numeric
return keyword.control
0 constant.numeric`,
  );
});

test("a multiplication is not a pointer type", async () => {
  const program = `dialect:english;

start() int {
  let a int := 2;
  let b int := 3;
  return a * b - 6;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
let storage.type.variable
a variable.other
int support.type.primitive
:= keyword.operator.assignment
2 constant.numeric
let storage.type.variable
b variable.other
int support.type.primitive
:= keyword.operator.assignment
3 constant.numeric
return keyword.control
a variable.other
* keyword.operator.arithmetic
b variable.other
- keyword.operator.arithmetic
6 constant.numeric`,
  );
});

test("modules and constants", async () => {
  const program = `dialect:english;

const MOST int := 5;

start() int {
  if math::min(MOST, 3) < MOST {
    return 0;
  }
  return 1;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
const storage.modifier
MOST variable.other.constant
int support.type.primitive
:= keyword.operator.assignment
5 constant.numeric
start entity.name.function.main
int support.type.primitive
if keyword.control
math entity.name.namespace
:: punctuation.accessor
min entity.name.function
MOST variable.other.constant
3 constant.numeric
< keyword.operator.comparison
MOST variable.other.constant
return keyword.control
0 constant.numeric
return keyword.control
1 constant.numeric`,
  );
});

test("formats and escapes in print_f", async () => {
  const program = String.raw`dialect:english;

start() int {
  print_f("%d of %.2f 100%%\n", 1, 2.5);
  return 0;
}`;

  assert.equal(
    await highlight(program),
    String.raw`dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
print_f support.function.builtin
" string.quoted.double
%d constant.other.placeholder
of string.quoted.double
%.2f constant.other.placeholder
100 string.quoted.double
%% constant.other.placeholder
\n constant.character.escape
" string.quoted.double
1 constant.numeric
2.5 constant.numeric
return keyword.control
0 constant.numeric`,
  );
});

test("a percent sign outside print_f is plain text", async () => {
  const program = String.raw`dialect:english;

start() int {
  print("%d \"quoted\"");
  return 0;
}`;

  assert.equal(
    await highlight(program),
    String.raw`dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
print support.function.builtin
" string.quoted.double
%d string.quoted.double
\" constant.character.escape
quoted string.quoted.double
\" constant.character.escape
" string.quoted.double
return keyword.control
0 constant.numeric`,
  );
});

test("byte literals", async () => {
  const program = String.raw`dialect:english;

start() int {
  let quote byte := '\'';
  let letter byte := 'a';
  return 0;
}`;

  assert.equal(
    await highlight(program),
    String.raw`dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
let storage.type.variable
quote variable.other
byte support.type.primitive
:= keyword.operator.assignment
' string.quoted.single
\' constant.character.escape
' string.quoted.single
let storage.type.variable
letter variable.other
byte support.type.primitive
:= keyword.operator.assignment
'a' string.quoted.single
return keyword.control
0 constant.numeric`,
  );
});

test("tests and asserts", async () => {
  const program = `dialect:english;

start() int {
  return 0;
}

test "adds" {
  assert_equal 1 + 1, 2;
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
start entity.name.function.main
int support.type.primitive
return keyword.control
0 constant.numeric
test keyword.other.test
" string.quoted.double
adds string.quoted.double
" string.quoted.double
assert_equal support.function.assert
1 constant.numeric
+ keyword.operator.arithmetic
1 constant.numeric
2 constant.numeric`,
  );
});

test("C libraries", async () => {
  const program = `dialect:english;

dep "c" {
  func abs(number int) int;
}

start() int {
  return abs(0);
}`;

  assert.equal(
    await highlight(program),
    `dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
dep keyword.other.dep
" string.quoted.double
c string.quoted.double
" string.quoted.double
func storage.type.function
abs entity.name.function
number variable.other
int support.type.primitive
int support.type.primitive
start entity.name.function.main
int support.type.primitive
return keyword.control
abs entity.name.function
0 constant.numeric`,
  );
});

test("comments", async () => {
  const program = `# let x; dialect:english;
dialect:english; # chosen
func half(n int) ( # a ) here
  int, error) {
  print("#1", '#'); # let x
}`;

  assert.equal(
    await highlight(program),
    `# let x; dialect:english; comment.line.number-sign
dialect keyword.other.dialect
: punctuation.separator
english constant.language.dialect
; punctuation.terminator
# chosen comment.line.number-sign
func storage.type.function
half entity.name.function
n variable.other
int support.type.primitive
# a ) here comment.line.number-sign
int support.type.primitive
error support.type.primitive
print support.function.builtin
" string.quoted.double
#1 string.quoted.double
" string.quoted.double
'#' string.quoted.single
# let x comment.line.number-sign`,
  );
});

test("a comment is coloured without a dialect line", async () => {
  assert.equal(
    await highlight("# to do"),
    "# to do comment.line.number-sign",
  );
});

test("a file without a dialect line has no keywords", async () => {
  assert.equal(await highlight("start() int {"), "");
});

test("every keyword of every dialect has a colour", async () => {
  const missing = [];
  for (const [dialect, keywords] of readDialects()) {
    const [header] = [...keywords].find(([, token]) => token === "DIALECT");
    for (const word of keywords.keys()) {
      const colours = await highlight(`${header}:${dialect};\n${word}`);
      const last = colours.split("\n").at(-1);
      if (!last.startsWith(`${word} `) || last.includes(" variable.")) {
        missing.push(`${dialect}: ${word}`);
      }
    }
  }
  assert.deepEqual(missing, []);
});
