import type { AnalysisResult, DemoScenario, Token } from "@/types/compiler";
// Fixed fixtures, deliberately independent from submitted source. This is NOT a lexer.
const tokens: Token[] = [
  { lexeme: "Int", type: "TYPE_INT", line: 2, column: 1 },
  { lexeme: "a", type: "ID", line: 2, column: 5 },
  { lexeme: "=", type: "ASSIGN", line: 2, column: 7 },
  { lexeme: "10", type: "INTEGER_LITERAL", line: 2, column: 9 },
  { lexeme: ";", type: "SEMICOLON", line: 2, column: 11 },
  { lexeme: "Float", type: "TYPE_FLOAT", line: 3, column: 1 },
  { lexeme: "b", type: "ID", line: 3, column: 7 },
  { lexeme: "=", type: "ASSIGN", line: 3, column: 9 },
  { lexeme: "20.5", type: "FLOAT_LITERAL", line: 3, column: 11 },
  { lexeme: ";", type: "SEMICOLON", line: 3, column: 15 },
];
export function createDemoResult(scenario: DemoScenario, elapsedMs: number): AnalysisResult {
  const error = scenario === "error";
  return { success: !error, validated: true, elapsedMs, mode: "demo", tokens,
    // Illustrative fixture for Int a = 10; cout << a; (not generated from submitted source).
    assembly: error ? null : ".data\na: 10\n\n.text\nLD a\nSTO $out_port\nHLT 0\n",
    diagnostics: error ? [
      { phase: "syntax", severity: "error", message: "Expected ';' after output expression.", line: 9, column: 19 },
      { phase: "semantic", severity: "error", message: "Identifier 'missing' is not declared in this scope.", line: 8, column: 24 },
      { phase: "semantic", severity: "warning", message: "Variable 'active' is declared but never used.", line: 4, column: 9 },
    ] : [],
    symbols: [
      { identifier: "a", type: "Int", category: "variable", scope: "0", used: true, init: true },
      { identifier: "b", type: "Float", category: "variable", scope: "0", used: true, init: true },
      { identifier: "active", type: "Boolean", category: "variable", scope: "0", used: false, init: true },
      { identifier: "message", type: "String", category: "variable", scope: "0", used: false, init: true },
      { identifier: "result", type: "Float", category: "variable", scope: "0.1", used: true, init: !error },
    ],
    console: ["DEMO — fixed sample data; your source was not analyzed.", "Showing a representative token subset (10 tokens).", "Lexical analysis fixture loaded.", error ? "Syntax and semantic fixtures contain 2 errors and 1 warning." : "Syntax and semantic success fixtures loaded.", "Connect your C++ executable to analyze your own source."],
  };
}
