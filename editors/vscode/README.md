# Swa for VS Code

Syntax highlighting, Run, Build and Test commands and debugging for `.swa`
files, in every dialect: English, French, Malinke, Soussou, Wolof, Igbo, Swahili
and Yoruba.

The first line of a file, such as `dialect:english;` or `làkk:wolof;`, chooses
the words that are coloured. Without that line, only comments, strings, bytes
and numbers are coloured.

## Install

You need Node.js and the `code` command.

```sh
cd editors/vscode
npm run package
code --install-extension swa-vscode-0.3.0.vsix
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

## Debug a program

Debugging works on Linux. It needs `gdb` and the
[C/C++ extension](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools)
from Microsoft.

Click to the left of a line number to set a breakpoint, then press **F5** or
choose **Debug File** next to the play button. The program is built again each
time, outside your project.

**Restart** needs an open folder. If you opened only a file, stop the program and
press **F5** again.

To give the program arguments, add this to `.vscode/launch.json`:

```json
{
  "version": "0.2.0",
  "configurations": [
    {
      "type": "swa",
      "request": "launch",
      "name": "Debug Swa file",
      "program": "${file}",
      "args": ["my_file.json"]
    }
  ]
}
```

## Change the colours

`syntaxes/swa.tmLanguage.json` is generated from `include/lexer/keywords.h`.
Do not edit it by hand.

- After a change to the keywords, run `npm run grammar`.
- To give a new kind of keyword a colour, add its token to `SCOPES` in
  `scripts/grammar.js`.
- To run the tests, run `npm ci` once, then `npm test`.
