import type { AnalysisResult, Diagnostic, SymbolEntry, Token } from "@/types/compiler";
export class AdapterError extends Error {}
function object(v: unknown): v is Record<string, unknown> { return typeof v === "object" && v !== null && !Array.isArray(v); }
function position(v: unknown): v is number { return typeof v === "number" && Number.isSafeInteger(v) && v > 0; }
function diagnostic(v: unknown): v is Diagnostic {
  return object(v) && ["lexical", "syntax", "semantic"].includes(String(v.phase)) && ["error", "warning", "info"].includes(String(v.severity)) && typeof v.message === "string" && (v.line === undefined || position(v.line)) && (v.column === undefined || position(v.column));
}
function token(v: unknown): v is Token { return object(v) && typeof v.lexeme === "string" && typeof v.type === "string" && position(v.line) && position(v.column); }
function symbol(v: unknown): v is SymbolEntry { return object(v) && ["identifier", "type", "category", "scope"].every(k => typeof v[k] === "string") && typeof v.used === "boolean" && (v.init === undefined || typeof v.init === "boolean"); }
export function adaptCompilerOutput(stdout: string, stderr: string, exitCode: number, elapsedMs: number, format: string): AnalysisResult {
  if (format === "text") {
    return { success: false, validated: false, mode: "real", elapsedMs, tokens: [], diagnostics: [], symbols: [], assembly: null,
      console: ["Real analyzer output. Structured adapter required to determine analysis status.", ...stdout.split(/\r?\n/).filter(Boolean), ...stderr.split(/\r?\n/).filter(Boolean).map(s => `[stderr] ${s}`), `Process exited with code ${exitCode}.`] };
  }
  let data: unknown;
  try { data = JSON.parse(stdout); } catch { throw new AdapterError("The analyzer did not return valid JSON. Configure ANALYZER_OUTPUT=text or adapt compiler-adapter.ts."); }
  if (!object(data) || typeof data.success !== "boolean" || !Array.isArray(data.tokens) || !data.tokens.every(token) || !Array.isArray(data.diagnostics) || !data.diagnostics.every(diagnostic) || !Array.isArray(data.symbols) || !data.symbols.every(symbol) || !Array.isArray(data.console) || !data.console.every(s => typeof s === "string") || (data.assembly !== undefined && data.assembly !== null && typeof data.assembly !== "string")) {
    throw new AdapterError("Analyzer JSON does not match the documented contract (tokens, diagnostics, symbols, console, success; optional assembly string).");
  }
  const success = data.success && exitCode === 0 && !data.diagnostics.some(d => d.severity === "error");
  return { success, assembly: success && typeof data.assembly === "string" ? data.assembly : null, validated: true, mode: "real", elapsedMs, tokens: data.tokens, diagnostics: data.diagnostics, symbols: data.symbols,
    console: [...data.console, ...stderr.split(/\r?\n/).filter(Boolean).map(s => `[stderr] ${s}`), ...(exitCode !== 0 ? [`Process exited with code ${exitCode}.`] : [])] };
}
