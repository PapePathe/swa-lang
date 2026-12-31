# Swa for VS Code

Syntax highlighting for `.swa` files, in every dialect: English, French,
Malinke, Soussou, Wolof, Igbo, Swahili and Yoruba.

The first line of a file, such as `dialect:english;` or `làkk:wolof;`, chooses
the words that are coloured. Without that line, only comments, strings, bytes
and numbers are coloured.

## Install

You need Node.js and the `code` command.

```sh
cd editors/vscode
npm run package
code --install-extension swa-vscode-0.1.0.vsix
```

Then run **Developer: Reload Window** in VS Code.

## Change the colours

`syntaxes/swa.tmLanguage.json` is generated from `include/lexer/keywords.h`.
Do not edit it by hand.

- After a change to the keywords, run `npm run grammar`.
- To give a new kind of keyword a colour, add its token to `SCOPES` in
  `scripts/grammar.js`.
- To run the tests, run `npm ci` once, then `npm test`.
