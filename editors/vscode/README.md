# Swa for VS Code

Syntax highlighting and Run, Build and Test commands for `.swa` files, in every
dialect: English, French,
Malinke, Soussou, Wolof, Igbo, Swahili and Yoruba.

The first line of a file, such as `dialect:english;` or `làkk:wolof;`, chooses
the words that are coloured. Without that line, only comments, strings, bytes
and numbers are coloured.

## Install

You need Node.js and the `code` command.

```sh
cd editors/vscode
npm run package
code --install-extension swa-vscode-0.2.0.vsix
```

Then run **Developer: Reload Window** in VS Code.

## Run a program

Install the `swa` compiler, open a `.swa` file and press the play button at the
top right of the editor. The arrow next to it also offers:

- **Test File** runs the `test` blocks of the file.
- **Build File** makes an executable next to the file.

All three are also in the Command Palette. They save your open Swa files first
and run in the folder of the file. Compiler errors are underlined in the editor
and listed in the Problems panel; a failed `assert` appears only in the
terminal.

If `swa` is not on your `PATH`, write its full path in the setting
`swa.compilerPath`.

## Change the colours

`syntaxes/swa.tmLanguage.json` is generated from `include/lexer/keywords.h`.
Do not edit it by hand.

- After a change to the keywords, run `npm run grammar`.
- To give a new kind of keyword a colour, add its token to `SCOPES` in
  `scripts/grammar.js`.
- To run the tests, run `npm ci` once, then `npm test`.
