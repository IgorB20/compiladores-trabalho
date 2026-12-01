import { mkdirSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const source = join(root, "compiler-code");
const output = join(root, "compiler/bin", process.platform === "win32" ? "analisador.exe" : "analisador");
mkdirSync(dirname(output), { recursive: true });
const result = spawnSync(process.env.CXX || "c++", [
  "-std=c++17", "-I", source,
  join(source, "main.cpp"),
  ...["Constants.cpp", "Lexico.cpp", "Sintatico.cpp", "Semantico.cpp"].map(name => join(source, name)),
  "-o", output,
], { stdio: "inherit", shell: false });
if (result.error) {
  console.error(`Unable to start C++ compiler: ${result.error.message}`);
  process.exit(1);
}
if (result.status !== 0) process.exit(result.status ?? 1);
console.log(`Analyzer built: ${output}`);
