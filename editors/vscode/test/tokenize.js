"use strict";

const fs = require("node:fs");
const path = require("node:path");
const oniguruma = require("vscode-oniguruma");
const textmate = require("vscode-textmate");

const GRAMMAR = path.join(__dirname, "../syntaxes/swa.tmLanguage.json");

async function loadGrammar() {
  const wasm = fs.readFileSync(
    require.resolve("vscode-oniguruma/release/onig.wasm"),
  );
  await oniguruma.loadWASM(wasm);
  const registry = new textmate.Registry({
    onigLib: Promise.resolve({
      createOnigScanner: (patterns) => new oniguruma.OnigScanner(patterns),
      createOnigString: (text) => new oniguruma.OnigString(text),
    }),
    loadGrammar: async () =>
      textmate.parseRawGrammar(fs.readFileSync(GRAMMAR, "utf8"), GRAMMAR),
  });
  return registry.loadGrammar("source.swa");
}

const grammar = loadGrammar();

async function tokenize(program) {
  const loaded = await grammar;
  const tokens = [];
  let state = textmate.INITIAL;
  for (const line of program.split("\n")) {
    const result = loaded.tokenizeLine(line, state);
    state = result.ruleStack;
    for (const token of result.tokens) {
      const text = line.slice(token.startIndex, token.endIndex).trim();
      const scope = token.scopes.at(-1).replace(/\.swa$/, "");
      if (text) {
        tokens.push([text, scope]);
      }
    }
  }
  return tokens;
}

async function highlight(program) {
  const tokens = await tokenize(program);
  return tokens
    .filter(([, scope]) => scope !== "source")
    .map(([text, scope]) => `${text} ${scope}`)
    .join("\n");
}

module.exports = { highlight, tokenize };
