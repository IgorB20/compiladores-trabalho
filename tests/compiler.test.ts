import { after, before, test } from "node:test";
import assert from "node:assert/strict";
import { mkdtemp, writeFile, rm, access } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { adaptCompilerOutput, AdapterError } from "../src/lib/compiler/compiler-adapter";
import { runCompiler, RunnerError, MAX_CODE_BYTES } from "../src/lib/compiler/compiler-runner";
import { POST } from "../src/app/api/analyze/route";
const originalEnv = { ...process.env };
let fixtureDir: string;
before(async () => { fixtureDir = await mkdtemp(join(tmpdir(), "compiler-ide-tests-")); });
const valid = { success: true, tokens: [{ lexeme: "a", type: "ID", line: 1, column: 5 }], diagnostics: [], symbols: [], console: ["done"] };
after(async () => { process.env = originalEnv; await rm(fixtureDir, { recursive: true, force: true }); });
function config() { delete process.env.ANALYZER_BIN; process.env.ANALYZER_INPUT = "stdin"; process.env.ANALYZER_OUTPUT = "json"; process.env.ANALYZER_TIMEOUT_MS = "5000"; }
async function executable(name: string, body: string) {
  const path = join(fixtureDir, name);
  await writeFile(path, `#!/usr/bin/env node\n${body}`, { mode: 0o700 });
  process.env.ANALYZER_BIN = path;
}
const request = { code: "Int a = 10;", filename: "main.comp" };
test("demo fixtures are explicit and scenario-driven, independent of source", async () => {
  config();
  const result = await runCompiler({ ...request, code: "not parsed", demoScenario: "error" });
  assert.equal(result.mode, "demo"); assert.equal(result.success, false);
  assert.equal(result.diagnostics.filter(d => d.severity === "error").length, 2);
  assert.match(result.console[0], /not analyzed/);
});
test("text output never claims validated success, even with exit zero", () => {
  const result = adaptCompilerOutput("Semantic error: undeclared", "", 0, 5, "text");
  assert.equal(result.validated, false); assert.equal(result.success, false); assert.equal(result.mode, "real");
  assert.equal(result.tokens.length, 0);
});
test("JSON contract is validated; nonzero exit and error diagnostics override success", () => {
  assert.equal(adaptCompilerOutput(JSON.stringify(valid), "", 0, 5, "json").success, true);
  assert.equal(adaptCompilerOutput(JSON.stringify(valid), "", 1, 5, "json").success, false);
  assert.equal(adaptCompilerOutput(JSON.stringify({ ...valid, diagnostics: [{ phase: "semantic", severity: "error", message: "bad" }] }), "", 0, 5, "json").success, false);
  assert.throws(() => adaptCompilerOutput("invalid", "", 0, 5, "json"), AdapterError);
  assert.throws(() => adaptCompilerOutput(JSON.stringify({ ...valid, tokens: [{ lexeme: "a", type: "ID", line: -1, column: 1 }] }), "", 0, 5, "json"), AdapterError);
});
test("assembly preserves source formatting and accepts older analyzers without the field", () => {
  const assembly = ".data\nvalue: 0\n\n.text\n\tLDI 10\nSTO value\nHLT 0\n";
  const result = adaptCompilerOutput(JSON.stringify({ ...valid, assembly }), "", 0, 1, "json");
  assert.equal(result.assembly, assembly);
  assert.equal(adaptCompilerOutput(JSON.stringify(valid), "", 0, 1, "json").assembly, null);
  assert.equal(adaptCompilerOutput(JSON.stringify({ ...valid, assembly: null }), "", 0, 1, "json").assembly, null);
  assert.equal(adaptCompilerOutput(assembly, "", 0, 1, "text").assembly, null);
  for (const assembly of [42, {}, [], true]) {
    assert.throws(() => adaptCompilerOutput(JSON.stringify({ ...valid, assembly }), "", 0, 1, "json"), AdapterError);
  }
});
test("failed analyses never expose partial assembly as a completed result", () => {
  const payload = { ...valid, assembly: ".data\npartial: 0\n" };
  assert.equal(adaptCompilerOutput(JSON.stringify({ ...payload, success: false }), "", 0, 1, "json").assembly, null);
  assert.equal(adaptCompilerOutput(JSON.stringify(payload), "", 1, 1, "json").assembly, null);
  assert.equal(adaptCompilerOutput(JSON.stringify({ ...payload, diagnostics: [{ phase: "semantic", severity: "error", message: "bad" }] }), "", 0, 1, "json").assembly, null);
});
test("symbol initialization preserves true, false, and missing legacy values; rejects invalid types", () => {
  const symbol = { identifier: "a", type: "Int", category: "variable", scope: "0", used: false };
  const payload = { ...valid, symbols: [{ ...symbol, init: true }, { ...symbol, init: false }, symbol] };
  const result = adaptCompilerOutput(JSON.stringify(payload), "", 0, 5, "json");
  assert.deepEqual(result.symbols.map(s => s.init), [true, false, undefined]);
  for (const init of ["false", 0, null]) {
    assert.throws(() => adaptCompilerOutput(JSON.stringify({ ...valid, symbols: [{ ...symbol, init }] }), "", 0, 5, "json"), AdapterError);
  }
});
test("real runner sends source through stdin and preserves stderr", async () => {
  config();
  await executable("stdin.mjs", `let code = ''; for await (const chunk of process.stdin) code += chunk; console.error('stderr log'); console.log(JSON.stringify({ ...${JSON.stringify(valid)}, console: [code] }));`);
  const result = await runCompiler(request);
  assert.equal(result.mode, "real"); assert.equal(result.success, true); assert.equal(result.console[0], request.code); assert.match(result.console[1], /stderr log/);
});
test("file mode uses a private fixed filename and removes temporary directory", async () => {
  config(); process.env.ANALYZER_INPUT = "file";
  await executable("file.mjs", `import { readFileSync } from 'node:fs'; console.log(JSON.stringify({ ...${JSON.stringify(valid)}, console: [readFileSync(process.argv[2], 'utf8'), process.argv[2]] }));`);
  const result = await runCompiler({ ...request, filename: "../../ignored.comp" });
  assert.equal(result.console[0], request.code); assert.match(result.console[1], /source\.comp$/);
  await assert.rejects(access(result.console[1]));
});
test("missing configured executable fails without demo fallback", async () => {
  config(); process.env.ANALYZER_BIN = join(fixtureDir, "missing");
  await assert.rejects(runCompiler(request), /Unable to start/);
});
test("timeout kills process and cleans file mode input", async () => {
  config(); process.env.ANALYZER_INPUT = "file"; process.env.ANALYZER_TIMEOUT_MS = "1500";
  const record = join(fixtureDir, "timed-path.txt");
  await executable("timeout.mjs", `import { writeFileSync } from 'node:fs'; writeFileSync(${JSON.stringify(record)}, process.argv[2]); setInterval(() => {}, 1000);`);
  await assert.rejects(runCompiler(request), (e: unknown) => e instanceof RunnerError && e.status === 504);
  const { readFile } = await import("node:fs/promises");
  const inputPath = await readFile(record, "utf8"); await assert.rejects(access(inputPath));
});
test("stdout + stderr are bounded", async () => {
  config(); await executable("overflow.mjs", `process.stdout.write('x'.repeat(600000)); process.stderr.write('x'.repeat(600000));`);
  await assert.rejects(runCompiler(request), /exceeded 1 MiB/);
});
test("source UTF-8 byte limit is enforced", async () => {
  config(); await assert.rejects(runCompiler({ ...request, code: "á".repeat(MAX_CODE_BYTES / 2 + 1) }), (e: unknown) => e instanceof RunnerError && e.status === 413);
});
test("route rejects malformed input and path-like names", async () => {
  config();
  for (const body of ['{bad', JSON.stringify({ code: 42, filename: "main.comp" }), JSON.stringify({ code: "x", filename: "../main.comp" }), JSON.stringify({ ...request, demoScenario: "unknown" })]) {
    const response = await POST(new Request("http://localhost/api/analyze", { method: "POST", body })); assert.equal(response.status, 400);
  }
  const oversized = await POST(new Request("http://localhost/api/analyze", { method: "POST", body: JSON.stringify({ ...request, code: "x".repeat(MAX_CODE_BYTES + 1) }) })); assert.equal(oversized.status, 413);
});
test("route returns normalized demo response and no-store header", async () => {
  config(); const response = await POST(new Request("http://localhost/api/analyze", { method: "POST", body: JSON.stringify(request) }));
  assert.equal(response.status, 200); assert.equal(response.headers.get("cache-control"), "no-store");
  const data = await response.json(); assert.equal(data.mode, "demo"); assert.equal(data.success, true);
});
