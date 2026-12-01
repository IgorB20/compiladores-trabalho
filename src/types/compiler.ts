export type Phase = "lexical" | "syntax" | "semantic";
export type Severity = "error" | "warning" | "info";
export type DemoScenario = "success" | "error";
export interface Diagnostic { phase: Phase; severity: Severity; message: string; line?: number; column?: number }
export interface Token { lexeme: string; type: string; line: number; column: number }
export interface SymbolEntry { identifier: string; type: string; category: string; scope: string; used: boolean; init?: boolean }
export interface AnalysisResult {
  success: boolean; elapsedMs: number; tokens: Token[]; diagnostics: Diagnostic[];
  symbols: SymbolEntry[]; console: string[]; assembly: string | null; mode: "demo" | "real";
  validated: boolean; // false for unstructured output: exit code alone does not prove analysis success
}
export interface AnalyzeRequest { code: string; filename: string; demoScenario?: DemoScenario }
export type AnalysisStatus = "Idle" | "Analyzing" | "Success" | "Error" | "Unverified";
