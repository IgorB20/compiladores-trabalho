import { spawn } from "node:child_process";
import { mkdtemp, writeFile, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import { performance } from "node:perf_hooks";
import { adaptCompilerOutput } from "./compiler-adapter";
import { createDemoResult } from "./compiler-mock";
import type { AnalyzeRequest, AnalysisResult } from "@/types/compiler";

export const MAX_CODE_BYTES = 256 * 1024;
export const MAX_OUTPUT_BYTES = 1024 * 1024;

export class RunnerError extends Error { constructor(message: string, public status = 502) { super(message); } }
let running = 0;
export async function runCompiler(request: AnalyzeRequest): Promise<AnalysisResult> {
  if (Buffer.byteLength(request.code, "utf8") > MAX_CODE_BYTES) throw new RunnerError("Source exceeds the 256 KiB limit.", 413);
  if (running >= 4) throw new RunnerError("Analyzer busy. Try again shortly.", 429);
  running++;
  let directory: string | undefined;
  const start = performance.now();
  try {
    const binary = process.env.ANALYZER_BIN?.trim();
    if (!binary) {
      await new Promise(resolve => setTimeout(resolve, 420));
      return createDemoResult(request.demoScenario ?? "success", Math.round(performance.now() - start));
    }
    const input = process.env.ANALYZER_INPUT || "stdin";
    const format = process.env.ANALYZER_OUTPUT || "text";
    if (!["stdin", "file"].includes(input) || !["text", "json"].includes(format)) throw new RunnerError("Invalid analyzer input/output configuration.", 500);
    const timeout = Number(process.env.ANALYZER_TIMEOUT_MS || "5000");
    if (!Number.isSafeInteger(timeout) || timeout < 100 || timeout > 60000) throw new RunnerError("ANALYZER_TIMEOUT_MS must be between 100 and 60000.", 500);
    const args: string[] = [];
    if (input === "file") {
      directory = await mkdtemp(join(tmpdir(), "compiler-ide-"));
      const file = join(directory, "source.comp"); // Client filename is metadata, never a filesystem path.
      await writeFile(file, request.code, { encoding: "utf8", mode: 0o600 });
      args.push(file);
    }
    const output = await new Promise<{ stdout: string; stderr: string; code: number }>((resolveProcess, reject) => {
      const child = spawn(resolve(process.cwd(), binary), args, { shell: false, stdio: ["pipe", "pipe", "pipe"], cwd: process.cwd(), windowsHide: true });
      const stdout: Buffer[] = [], stderr: Buffer[] = [];
      let size = 0;
      let failure: Error | undefined;
      const stop = (error: Error) => { failure ??= error; child.kill("SIGKILL"); };
      const timer = setTimeout(() => stop(new RunnerError(`Analyzer exceeded ${timeout} ms.`, 504)), timeout);
      const collect = (target: Buffer[], chunk: Buffer) => { size += chunk.length; if (size > MAX_OUTPUT_BYTES) stop(new RunnerError("Analyzer output exceeded 1 MiB.")); else target.push(chunk); };
      child.stdout.on("data", (chunk: Buffer) => collect(stdout, chunk));
      child.stderr.on("data", (chunk: Buffer) => collect(stderr, chunk));
      child.stdin.on("error", (error: NodeJS.ErrnoException) => { if (error.code !== "EPIPE" && error.code !== "ERR_STREAM_DESTROYED") stop(new RunnerError("Unable to send source to analyzer.")); });
      child.on("error", () => { failure ??= new RunnerError("Unable to start analyzer. Check ANALYZER_BIN and executable permissions."); });
      child.on("close", (code, signal) => {
        clearTimeout(timer);
        if (failure) reject(failure);
        else if (signal) reject(new RunnerError(`Analyzer terminated by ${signal}.`));
        else resolveProcess({ stdout: Buffer.concat(stdout).toString("utf8"), stderr: Buffer.concat(stderr).toString("utf8"), code: code ?? 1 });
      });
      child.stdin.end(input === "stdin" ? request.code : undefined);
    });
    return adaptCompilerOutput(output.stdout, output.stderr, output.code, Math.round(performance.now() - start), format);
  } finally { try { if (directory) await rm(directory, { recursive: true, force: true }); } finally { running--; } }
}
