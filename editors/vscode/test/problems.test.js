"use strict";

const assert = require("node:assert/strict");
const { test } = require("node:test");
const { contributes } = require("../package.json");

function problemsIn(output) {
  const [title, location] = contributes.problemMatchers[0].pattern.map(
    ({ regexp }) => new RegExp(regexp),
  );
  const lines = output.split("\n");
  return lines.flatMap((line, i) => {
    const problem = title.exec(line);
    const place = location.exec(lines[i + 1] ?? "");
    return problem && place ? [[problem[1], ...place.slice(1)]] : [];
  });
}

test("two errors in one file", () => {
  const output = `\x1b[1;31mtype check error\x1b[0m: Incompatible type
  --> /home/awa/bad.swa:4:16
   |
 4 |   let a int := "x";
   |                \x1b[1;31m^\x1b[0m Expected Int but got String

\x1b[1;31mtype check error\x1b[0m: b does not exist
  --> /home/awa/bad.swa:5:10
   |
 5 |   return b;
   |          \x1b[1;31m^\x1b[0m
`;

  assert.deepEqual(problemsIn(output), [
    ["Incompatible type", "/home/awa/bad.swa", "4", "16"],
    ["b does not exist", "/home/awa/bad.swa", "5", "10"],
  ]);
});

test("an error in French", () => {
  const output = `\x1b[1;31merreur de type\x1b[0m: b n'existe pas
  --> /home/awa/mauvais.swa:4:13
`;

  assert.deepEqual(problemsIn(output), [
    ["b n'existe pas", "/home/awa/mauvais.swa", "4", "13"],
  ]);
});

test("an error without colours", () => {
  const output = `error: Unexpected token: \`\`\`=\`\`\`
  --> /home/awa/my programs/bad.swa:4:13
`;

  assert.deepEqual(problemsIn(output), [
    [
      "Unexpected token: ```=```",
      "/home/awa/my programs/bad.swa",
      "4",
      "13",
    ],
  ]);
});

test("the output of a program is not an error", () => {
  const output = `Awa: 36
Moussa: 25
`;

  assert.deepEqual(problemsIn(output), []);
});
