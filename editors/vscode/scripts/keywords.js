"use strict";

const fs = require("node:fs");
const path = require("node:path");

const KEYWORDS_HEADER = path.join(
  __dirname,
  "../../../include/lexer/keywords.h",
);

function readDialects() {
  const source = fs
    .readFileSync(KEYWORDS_HEADER, "utf8")
    .replace(/\/\/.*$/gm, "");

  const tables = new Map();
  const table = /> (KEYWORDS_\w+) = \{([\s\S]*?)\};/g;
  for (const [, name, body] of source.matchAll(table)) {
    const words = new Map();
    const entry = /\{\s*"([^"]+)",\s*TokenType::(\w+)\s*\}/g;
    for (const [, word, token] of body.matchAll(entry)) {
      words.set(word, token);
    }
    tables.set(name, words);
  }

  const dialects = new Map();
  for (const [, name, table] of source.matchAll(
    /\{\s*"(\w+)",\s*&(KEYWORDS_\w+)\s*\}/g,
  )) {
    if (!tables.has(table)) {
      throw new Error(`${KEYWORDS_HEADER}: cannot read ${table}`);
    }
    dialects.set(name, tables.get(table));
  }

  if (dialects.size === 0) {
    throw new Error(`${KEYWORDS_HEADER}: no dialect found`);
  }
  return dialects;
}

module.exports = { readDialects };
