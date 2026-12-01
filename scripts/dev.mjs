import { spawn } from "node:child_process";
const input = process.argv.slice(2),
  args = ["dev"];
let host = "0.0.0.0";
for (let i = 0; i < input.length; i++) {
  if (["--host", "--hostname"].includes(input[i])) {
    host = input[++i];
  } else if (input[i] === "--strictPort") {
  } else args.push(input[i]);
}
args.push("--hostname", host);
const child = spawn(
  process.execPath,
  ["node_modules/next/dist/bin/next", ...args],
  { stdio: "inherit", env: process.env },
);
for (const signal of ["SIGINT", "SIGTERM"])
  process.on(signal, () => child.kill(signal));
child.on("exit", (code) => process.exit(code ?? 0));
