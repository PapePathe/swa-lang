"use strict";

const fs = require("node:fs");
const path = require("node:path");
const { readDialects } = require("./keywords");

const GRAMMAR = path.join(__dirname, "../syntaxes/swa.tmLanguage.json");

const SCOPES = {
  "keyword.control.swa": [
    "IF",
    "ELSE",
    "WHILE",
    "BREAK",
    "CONTINUE",
    "RETURN",
  ],
  "keyword.other.dialect.swa": ["DIALECT"],
  "keyword.other.dep.swa": ["DEP"],
  "keyword.other.test.swa": ["TEST"],
  "keyword.operator.wordlike.swa": ["AND", "OR"],
  "storage.type.function.swa": ["FUNCTION"],
  "storage.type.struct.swa": ["STRUCT"],
  "storage.type.variable.swa": ["LET"],
  "storage.modifier.swa": ["CONST", "VARIADIC"],
  "support.type.primitive.swa": [
    "INT",
    "INT64",
    "BYTE",
    "ANY",
    "MAP",
    "ERROR",
    "FLOAT",
    "STRING",
    "BOOL",
  ],
  "constant.language.swa": ["TRUE", "FALSE", "ZERO"],
  "entity.name.function.main.swa": ["MAIN"],
  "support.function.builtin.swa": ["PRINT", "PRINT_F", "SIZE"],
  "support.function.assert.swa": [
    "TEST_ASSERT_FALSE",
    "TEST_ASSERT_TRUE",
    "TEST_ASSERT_EQUAL",
    "TEST_ASSERT_NOT_EQUAL",
    "TEST_ASSERT_LESS_THAN",
    "TEST_ASSERT_GREATER_THAN",
    "TEST_ASSERT_GREATER_THAN_OR_EQUALS",
    "TEST_ASSERT_LESS_THAN_OR_EQUALS",
  ],
};

const LETTER = "A-Za-z_\\x{80}-\\x{10FFFF}";
const START = `(?<![0-9${LETTER}])`;
const END = `(?![0-9${LETTER}])`;
const NAME = `${START}[${LETTER}][0-9${LETTER}]*`;

const include = (name) => ({ include: `#${name}` });

function scopeOf(token) {
  const found = Object.entries(SCOPES).find(([, tokens]) =>
    tokens.includes(token),
  );
  if (!found) {
    throw new Error(
      `TokenType::${token} has no colour: add it to SCOPES in scripts/grammar.js`,
    );
  }
  return found[0];
}

function wordsOf(keywords, ...tokens) {
  const words = [...keywords]
    .filter(([, token]) => tokens.includes(token))
    .map(([word]) => word)
    .sort();
  return `${START}(?:${words.join("|")})${END}`;
}

function keywordPatterns(keywords) {
  for (const token of keywords.values()) {
    scopeOf(token);
  }
  return Object.entries(SCOPES).map(([name, tokens]) => ({
    name,
    match: wordsOf(keywords, ...tokens),
  }));
}

function dialectRules(dialect, keywords) {
  const keyword = wordsOf(keywords, ...keywords.values());
  const map = wordsOf(keywords, "MAP");
  const name = `(?!${keyword})${NAME}`;
  const typePrefix = `(?:\\*|\\[[0-9]*\\]|${map}\\[${NAME}\\])*`;
  const keywordRule = include(`${dialect}-keywords`);
  const typeName = { name: "entity.name.type.swa", match: NAME };

  return {
    [`${dialect}-file`]: {
      begin: `^\\s*(${wordsOf(keywords, "DIALECT")})\\s*(:)\\s*(${dialect})\\s*(;)`,
      beginCaptures: {
        1: { name: "keyword.other.dialect.swa" },
        2: { name: "punctuation.separator.swa" },
        3: { name: "constant.language.dialect.swa" },
        4: { name: "punctuation.terminator.swa" },
      },
      end: "(?!)",
      patterns: [
        include("comments"),
        include(`${dialect}-print-format`),
        include(`${dialect}-definitions`),
        keywordRule,
        include(`${dialect}-types`),
        include("literals"),
        include("names"),
        include("operators"),
      ],
    },
    [`${dialect}-keywords`]: { patterns: keywordPatterns(keywords) },
    [`${dialect}-print-format`]: {
      begin: `(${wordsOf(keywords, "PRINT_F")})\\s*\\(\\s*(")`,
      beginCaptures: {
        1: { name: "support.function.builtin.swa" },
        2: { name: "string.quoted.double.swa" },
      },
      end: '"',
      endCaptures: { 0: { name: "string.quoted.double.swa" } },
      contentName: "string.quoted.double.swa",
      patterns: [
        include("escapes"),
        {
          name: "constant.other.placeholder.swa",
          match:
            "%(?:%|[-+#0]*(?:[0-9]+|\\*)?(?:\\.(?:[0-9]+|\\*))?(?:hh|h|ll|l|z)?[diouxXeEfFgGaAcsp])",
        },
      ],
    },
    [`${dialect}-definitions`]: {
      patterns: [
        {
          match: `(${wordsOf(keywords, "FUNCTION")})\\s+(${name})`,
          captures: {
            1: { name: "storage.type.function.swa" },
            2: { name: "entity.name.function.swa" },
          },
        },
        {
          match: `(${wordsOf(keywords, "STRUCT")})\\s+(${name})`,
          captures: {
            1: { name: "storage.type.struct.swa" },
            2: { name: "entity.name.type.swa" },
          },
        },
      ],
    },
    [`${dialect}-types`]: {
      patterns: [
        {
          match: `(${NAME})\\s+(${typePrefix})(${name})`,
          captures: {
            1: { patterns: [include("names")] },
            2: {
              patterns: [
                keywordRule,
                typeName,
                include("literals"),
                include("operators"),
              ],
            },
            3: { name: "entity.name.type.swa" },
          },
        },
        {
          match: `(?<=\\))\\s*(\\**)(${name})`,
          captures: {
            1: { patterns: [include("operators")] },
            2: { name: "entity.name.type.swa" },
          },
        },
        {
          match: `(?<=\\[\\])(\\*+)(${name})`,
          captures: {
            1: { patterns: [include("operators")] },
            2: { name: "entity.name.type.swa" },
          },
        },
        { name: "entity.name.type.swa", match: `(?<=\\])${name}` },
        {
          begin: "(?<=\\))\\s+\\(",
          end: "\\)",
          patterns: [
            include("comments"),
            keywordRule,
            typeName,
            include("operators"),
          ],
        },
      ],
    },
  };
}

const SHARED_RULES = {
  comments: {
    patterns: [{ name: "comment.line.number-sign.swa", match: "#.*$" }],
  },
  literals: {
    patterns: [
      {
        name: "string.quoted.double.swa",
        begin: '"',
        end: '"',
        patterns: [include("escapes")],
      },
      {
        name: "string.quoted.single.swa",
        match: "'(?:(\\\\[ntr0\"'\\\\])|[\\x00-\\x26\\x28-\\x5B\\x5D-\\x7F])'",
        captures: { 1: { name: "constant.character.escape.swa" } },
      },
      {
        name: "constant.numeric.swa",
        match: `${START}[0-9]+(?:\\.[0-9]*)?`,
      },
    ],
  },
  escapes: {
    patterns: [
      { name: "constant.character.escape.swa", match: '\\\\[ntr"\\\\]' },
    ],
  },
  names: {
    patterns: [
      {
        match: `(${NAME})\\s*(::)`,
        captures: {
          1: { name: "entity.name.namespace.swa" },
          2: { name: "punctuation.accessor.swa" },
        },
      },
      {
        name: "entity.name.type.swa",
        match: `${NAME}(?=\\s*\\{\\s*${NAME}\\s*:(?![:=]))|${START}[A-Z][0-9${LETTER}]*(?=\\{)`,
      },
      { name: "entity.name.function.swa", match: `${NAME}(?=\\s*\\()` },
      {
        name: "variable.other.property.swa",
        match: `(?<=\\.)${NAME}|${NAME}(?=\\s*:(?![:=]))`,
      },
      {
        name: "variable.other.constant.swa",
        match: `${START}[A-Z][A-Z0-9_]+${END}`,
      },
      { name: "variable.other.swa", match: NAME },
    ],
  },
  operators: {
    patterns: [
      { name: "keyword.operator.variadic.swa", match: "\\.\\.\\." },
      { name: "keyword.operator.assignment.swa", match: ":=|[-+*]=" },
      { name: "keyword.operator.comparison.swa", match: "[!<>]=|[<>=]" },
      { name: "keyword.operator.logical.swa", match: "&&|\\|\\||!" },
      { name: "keyword.operator.address.swa", match: "&" },
      { name: "keyword.operator.arithmetic.swa", match: "\\*\\*|[-+*/]" },
    ],
  },
};

function buildGrammar(dialects) {
  const repository = {};
  for (const [dialect, keywords] of dialects) {
    Object.assign(repository, dialectRules(dialect, keywords));
  }
  return {
    name: "Swa",
    scopeName: "source.swa",
    patterns: [
      ...[...dialects.keys()].map((dialect) => include(`${dialect}-file`)),
      include("comments"),
      include("literals"),
    ],
    repository: { ...repository, ...SHARED_RULES },
  };
}

const text = `${JSON.stringify(buildGrammar(readDialects()), null, 2)}\n`;
if (!process.argv.includes("--check")) {
  fs.writeFileSync(GRAMMAR, text);
} else if (
  !fs.existsSync(GRAMMAR) ||
  fs.readFileSync(GRAMMAR, "utf8") !== text
) {
  console.error(
    "syntaxes/swa.tmLanguage.json does not match include/lexer/keywords.h: run npm run grammar",
  );
  process.exit(1);
}
