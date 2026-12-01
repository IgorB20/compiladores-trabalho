import { Check, CircleAlert, CircleCheck, Info, Terminal, ArrowUpRight } from "lucide-react";
import type { AnalysisResult, Diagnostic } from "@/types/compiler";
export function EmptyPanel({ title = "Ready when you are", description = "Run an analysis to see what’s happening under the hood." }: { title?: string; description?: string }) { return <div className="empty-panel"><span className="empty-icon"><Terminal size={23} strokeWidth={1.4}/></span><div><h3>{title}</h3><p>{description}</p><span className="empty-shortcut"><kbd>⌘</kbd> + <kbd>Enter</kbd><span>to analyze your code</span></span></div></div>; }
export function ConsolePanel({ result, error }: { result?: AnalysisResult; error?: string }) {
  if (error) return <div className="console-content"><div className="console-line error"><CircleAlert size={14}/><span>{error}</span></div><p className="console-subtle">Check the analyzer configuration and try again.</p></div>;
  if (!result) return <EmptyPanel/>;
  return <div className="console-content"><div className={`console-summary ${!result.validated ? "warning" : result.success ? "success" : "error"}`}>{result.success ? <CircleCheck size={15}/> : <CircleAlert size={15}/>}<strong>{!result.validated ? "Output received · analysis unverified" : result.success ? "Analysis completed successfully" : "Analysis completed with errors"}</strong><span>{result.elapsedMs} ms</span></div>{result.console.map((line, i) => <div className="console-line" key={i}><span className="log-number">{String(i + 1).padStart(2, "0")}</span><span>{line}</span></div>)}</div>;
}
export function TokensPanel({ result }: { result?: AnalysisResult }) { if (!result) return <EmptyPanel title="Follow every token" description="Recognized lexemes and their source positions will appear here."/>; return <div className="table-wrap"><table><thead><tr><th>#</th><th>Lexeme</th><th>Token</th><th>Line</th><th>Column</th></tr></thead><tbody>{result.tokens.map((t, i) => <tr key={i}><td className="muted mono">{String(i + 1).padStart(2, "0")}</td><td className="mono token-lexeme">{t.lexeme}</td><td><span className="token-type">{t.type}</span></td><td className="mono">{t.line}</td><td className="mono">{t.column}</td></tr>)}</tbody></table>{!result.tokens.length && <p className="panel-note">No structured tokens returned by the analyzer.</p>}</div>; }
export function SymbolTablePanel({ result }: { result?: AnalysisResult }) {
  if (!result) return <EmptyPanel title="Meet your symbols" description="Identifiers, types, scopes, and initialization from the semantic analyzer." />;
  return (
    <div className="table-wrap">
      <table>
        <thead><tr><th>Identifier</th><th>Type</th><th>Category</th><th>Scope</th><th>Used</th><th>Init</th></tr></thead>
        <tbody>{result.symbols.map((symbol, index) => (
          <tr key={index}>
            <td className="mono token-lexeme">{symbol.identifier}</td>
            <td><span className="type-tag">{symbol.type}</span></td>
            <td>{symbol.category}</td>
            <td className="mono muted">{symbol.scope}</td>
            <td><span className={symbol.used ? "used-label" : "muted"}>{symbol.used && <Check size={12} />}{symbol.used ? "Yes" : "No"}</span></td>
            <td><span className={symbol.init ? "used-label" : "muted"} title={symbol.init === undefined ? "Initialization state not provided by analyzer" : undefined}>
              {symbol.init && <Check size={12} />}{symbol.init === undefined ? "—" : symbol.init ? "Yes" : "No"}
            </span></td>
          </tr>
        ))}</tbody>
      </table>
      {!result.symbols.length && <p className="panel-note">No structured symbols returned by the analyzer.</p>}
    </div>
  );
}
function DiagnosticList({ diagnostics, onNavigate }: { diagnostics: Diagnostic[]; onNavigate: (d: Diagnostic) => void }) { return <div className="diagnostic-list">{diagnostics.map((d, i) => <button className={`diagnostic-row ${d.severity}`} key={i} onClick={() => onNavigate(d)} disabled={!d.line}><span className="diagnostic-icon">{d.severity === "info" ? <Info size={15}/> : <CircleAlert size={15}/>}</span><span className="phase-label">{d.phase}</span><span className="diagnostic-message">{d.message}</span><span className="diagnostic-position">{d.line ? `Ln ${d.line}${d.column ? `, Col ${d.column}` : ""}` : "—"}</span>{d.line && <ArrowUpRight size={13}/>}</button>)}</div>; }
export function ProblemsPanel({ result, onNavigate }: { result?: AnalysisResult; onNavigate: (d: Diagnostic) => void }) { if (!result) return <EmptyPanel title="A little clarity for every error" description="Errors and warnings from all analysis phases will appear here."/>; if (!result.diagnostics.length) return result.validated ? <div className="phase-success"><CircleCheck size={20}/><div><h3>No problems detected</h3><p>{result.mode === "demo" ? "Success demo fixture. Try the diagnostics example to explore errors." : "Your analyzer returned no diagnostics."}</p></div></div> : <EmptyPanel title="Diagnostics unavailable" description="Configure the structured adapter to populate this panel."/>; return <DiagnosticList diagnostics={result.diagnostics} onNavigate={onNavigate}/>; }
