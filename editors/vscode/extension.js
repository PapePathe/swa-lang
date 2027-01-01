"use strict";

const crypto = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");
const vscode = require("vscode");

const TITLES = { run: "Run", test: "Test", build: "Build" };
const CPP_EXTENSION = "ms-vscode.cpptools";

function isExecutable(file) {
  try {
    fs.accessSync(file, fs.constants.X_OK);
    return fs.statSync(file).isFile();
  } catch {
    return false;
  }
}

function findProgram(command) {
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

async function prepareCompiler(target) {
  const configured = vscode.workspace
    .getConfiguration("swa", target)
    .get("compilerPath");
  const compiler = findProgram(configured);
  if (!compiler) {
    await reportMissingCompiler(configured);
    return undefined;
  }

  if (!(await saveSwaFiles())) {
    vscode.window.showErrorMessage("A Swa file could not be saved.");
    return undefined;
  }
  return compiler;
}

function createTask(compiler, title, definition, target) {
  const { command, file, output } = definition;
  const args = output ? [command, file, "-o", output] : [command, file];
  const task = new vscode.Task(
    { type: "swa", ...definition },
    vscode.workspace.getWorkspaceFolder(target) ?? vscode.TaskScope.Global,
    `${title} ${path.basename(file)}`,
    "swa",
    new vscode.ProcessExecution(compiler, args, { cwd: path.dirname(file) }),
    "$swa",
  );
  task.presentationOptions = {
    reveal: vscode.TaskRevealKind.Always,
    panel: vscode.TaskPanelKind.Dedicated,
    focus: command === "run",
    clear: true,
    showReuseMessage: false,
  };
  return task;
}

function swaFile(uri) {
  const target = uri ?? vscode.window.activeTextEditor?.document.uri;
  if (target?.scheme === "file") {
    return target;
  }
  vscode.window.showErrorMessage("Save the Swa program to a file first.");
  return undefined;
}

async function runOnce(task) {
  const { command, file, output } = task.definition;
  const isSame = ({ execution }) => {
    const other = execution.task.definition;
    return (
      other.type === "swa" &&
      other.command === command &&
      other.file === file &&
      other.output === output
    );
  };

  const listeners = [];
  const ended = new Promise((resolve) => {
    let started = false;
    let exitCode;
    listeners.push(
      vscode.tasks.onDidStartTaskProcess((event) => {
        started ||= isSame(event) && event.processId !== undefined;
      }),
      vscode.tasks.onDidEndTaskProcess((event) => {
        if (isSame(event)) {
          exitCode = event.exitCode;
        }
      }),
      vscode.tasks.onDidEndTask((event) => {
        if (isSame(event)) {
          resolve({ started, exitCode });
        }
      }),
    );
  });
  try {
    await vscode.tasks.executeTask(task);
    return await ended;
  } finally {
    listeners.forEach((listener) => listener.dispose());
  }
}

async function runToEnd(task) {
  let result = await runOnce(task);
  if (!result.started) {
    // Without an open folder, the first task of a VS Code window ends before
    // its process starts.
    result = await runOnce(task);
  }
  return result.exitCode;
}

async function execute(command, uri) {
  const target = swaFile(uri);
  const compiler = target && (await prepareCompiler(target));
  if (!compiler) {
    return;
  }
  const definition = { command, file: target.fsPath };
  runToEnd(createTask(compiler, TITLES[command], definition, target)).catch(
    (error) => vscode.window.showErrorMessage(String(error)),
  );
}

async function findDebugger() {
  if (process.platform !== "linux") {
    vscode.window.showErrorMessage("Swa can only be debugged on Linux for now.");
    return undefined;
  }

  const cpp = vscode.extensions.getExtension(CPP_EXTENSION);
  if (!cpp) {
    const show = "Show Extension";
    const choice = await vscode.window.showErrorMessage(
      "Debugging Swa needs the C/C++ extension from Microsoft. Install it, then try again.",
      show,
    );
    if (choice === show) {
      await vscode.commands.executeCommand(
        "workbench.extensions.search",
        `@id:${CPP_EXTENSION}`,
      );
    }
    return undefined;
  }

  await cpp.activate();

  const gdb = findProgram("gdb");
  if (!gdb) {
    vscode.window.showErrorMessage(
      "Debugging Swa needs gdb. Install the gdb package of your system, then try again.",
    );
  }
  return gdb;
}

async function createDebugBuild(file, storage) {
  const target = vscode.Uri.file(file);
  const compiler = await prepareCompiler(target);
  if (!compiler) {
    return undefined;
  }

  const id = crypto.createHash("sha256").update(file).digest("hex");
  const folder = path.join(storage, "debug", id.slice(0, 16));
  const output = path.join(folder, path.basename(file, ".swa"));
  await fs.promises.mkdir(folder, { recursive: true });
  await fs.promises.rm(output, { force: true });

  const definition = { command: "build", file, output };
  return createTask(compiler, "Build for debugging", definition, target);
}

class SwaTaskProvider {
  constructor() {
    this.debugBuilds = new Map();
  }

  addDebugBuild(task) {
    this.debugBuilds.set(task.definition.output, task);
  }

  provideTasks() {
    return [...this.debugBuilds.values()];
  }

  resolveTask({ definition }) {
    const target = vscode.Uri.file(definition.file);
    const compiler = findProgram(
      vscode.workspace.getConfiguration("swa", target).get("compilerPath"),
    );
    const title = TITLES[definition.command];
    return compiler && title
      ? createTask(compiler, title, definition, target)
      : undefined;
  }
}

class SwaDebugConfigurationProvider {
  constructor(storage, tasks) {
    this.storage = storage;
    this.tasks = tasks;
  }

  resolveDebugConfiguration(folder, config) {
    if (config.program) {
      return config;
    }
    const target = swaFile();
    return (
      target && {
        ...config,
        type: "swa",
        request: "launch",
        name: config.name || `Debug ${path.basename(target.fsPath)}`,
        program: target.fsPath,
      }
    );
  }

  async resolveDebugConfigurationWithSubstitutedVariables(folder, config) {
    const gdb = await findDebugger();
    const build = gdb && (await createDebugBuild(config.program, this.storage));
    if (!build) {
      return undefined;
    }
    if ((await runToEnd(build)) !== 0) {
      vscode.window.showErrorMessage(
        `${path.basename(config.program)} could not be built. The errors are in the Problems panel and the terminal.`,
      );
      return undefined;
    }

    // VS Code ignores a preLaunchTask added here on the first start, and runs
    // it on a restart.
    this.tasks.addDebugBuild(build);
    return {
      ...config,
      type: "cppdbg",
      program: build.definition.output,
      preLaunchTask: build.definition,
      args: config.args ?? [],
      cwd: config.cwd ?? path.dirname(config.program),
      stopAtEntry: config.stopAtEntry ?? false,
      externalConsole: false,
      MIMode: "gdb",
      miDebuggerPath: gdb,
    };
  }
}

async function debugFile(uri) {
  const target = swaFile(uri);
  if (!target) {
    return false;
  }
  return vscode.debug.startDebugging(
    vscode.workspace.getWorkspaceFolder(target),
    {
      type: "swa",
      request: "launch",
      name: `Debug ${path.basename(target.fsPath)}`,
      program: target.fsPath,
    },
  );
}

function activate(context) {
  for (const command of Object.keys(TITLES)) {
    context.subscriptions.push(
      vscode.commands.registerCommand(`swa.${command}`, (uri) =>
        execute(command, uri),
      ),
    );
  }
  const tasks = new SwaTaskProvider();
  context.subscriptions.push(
    vscode.tasks.registerTaskProvider("swa", tasks),
    vscode.commands.registerCommand("swa.debug", debugFile),
    vscode.debug.registerDebugConfigurationProvider(
      "swa",
      new SwaDebugConfigurationProvider(context.globalStorageUri.fsPath, tasks),
    ),
  );
}

module.exports = { activate };
