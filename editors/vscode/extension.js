"use strict";

const fs = require("node:fs");
const path = require("node:path");
const vscode = require("vscode");

const TITLES = { run: "Run", test: "Test", build: "Build" };

function isExecutable(file) {
  try {
    fs.accessSync(file, fs.constants.X_OK);
    return fs.statSync(file).isFile();
  } catch {
    return false;
  }
}

function findCompiler(command) {
  if (path.isAbsolute(command)) {
    return isExecutable(command) ? command : undefined;
  }
  if (path.basename(command) !== command) {
    return undefined;
  }
  return (process.env.PATH ?? "")
    .split(path.delimiter)
    .filter(path.isAbsolute)
    .flatMap((folder) => [
      path.join(folder, command),
      path.join(folder, `${command}.exe`),
    ])
    .find(isExecutable);
}

async function reportMissingCompiler(command) {
  const settings = "Open Settings";
  const choice = await vscode.window.showErrorMessage(
    `Cannot find the Swa compiler "${command}". Install swa, or write its full path in the setting swa.compilerPath.`,
    settings,
  );
  if (choice === settings) {
    await vscode.commands.executeCommand(
      "workbench.action.openSettings",
      "swa.compilerPath",
    );
  }
}

async function saveSwaFiles() {
  const unsaved = vscode.workspace.textDocuments.filter(
    (document) =>
      document.languageId === "swa" &&
      document.uri.scheme === "file" &&
      document.isDirty,
  );
  const saved = await Promise.all(unsaved.map((document) => document.save()));
  return saved.every(Boolean);
}

async function execute(command, uri) {
  const target = uri ?? vscode.window.activeTextEditor?.document.uri;
  if (!target || target.scheme !== "file") {
    vscode.window.showErrorMessage("Save the Swa program to a file first.");
    return undefined;
  }

  const configured = vscode.workspace
    .getConfiguration("swa", target)
    .get("compilerPath");
  const compiler = findCompiler(configured);
  if (!compiler) {
    await reportMissingCompiler(configured);
    return undefined;
  }

  if (!(await saveSwaFiles())) {
    vscode.window.showErrorMessage("A Swa file could not be saved.");
    return undefined;
  }

  const file = target.fsPath;
  const task = new vscode.Task(
    { type: "swa", command, file },
    vscode.workspace.getWorkspaceFolder(target) ?? vscode.TaskScope.Global,
    `${TITLES[command]} ${path.basename(file)}`,
    "swa",
    new vscode.ProcessExecution(compiler, [command, file], {
      cwd: path.dirname(file),
    }),
    "$swa",
  );
  task.presentationOptions = {
    reveal: vscode.TaskRevealKind.Always,
    panel: vscode.TaskPanelKind.Dedicated,
    focus: command === "run",
    clear: true,
    showReuseMessage: false,
  };
  return vscode.tasks.executeTask(task);
}

function activate(context) {
  for (const command of Object.keys(TITLES)) {
    context.subscriptions.push(
      vscode.commands.registerCommand(`swa.${command}`, (uri) =>
        execute(command, uri),
      ),
    );
  }
}

module.exports = { activate };
