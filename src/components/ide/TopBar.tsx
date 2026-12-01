import { Play, LoaderCircle } from "lucide-react";
import type { AnalysisStatus, DemoScenario } from "@/types/compiler";

interface TopBarProps {
  status: AnalysisStatus;
  mode: "demo" | "real";
  scenario: DemoScenario;
  onScenario: (scenario: DemoScenario) => void;
  onAnalyze: () => void;
}

export default function TopBar({ status, mode, scenario, onScenario, onAnalyze }: TopBarProps) {
  return (
    <header className="topbar">
      <span className="brand">Compiler IDE</span>
      <div className="top-actions">
        {mode === "demo" && (
          <select aria-label="Demo scenario" title="Demo mode: results are sample data, not an analysis of your source" value={scenario} onChange={event => onScenario(event.target.value as DemoScenario)}>
            <option value="success">Demo · Success</option>
            <option value="error">Demo · Error</option>
          </select>
        )}
        <span className={`status-pill ${status.toLowerCase()}`} role="status">{status}</span>
        <button className="analyze-button" onClick={onAnalyze} disabled={status === "Analyzing"} title="Analyze (⌘ Enter / Ctrl Enter)">
          {status === "Analyzing" ? <LoaderCircle size={14} className="spin" /> : <Play size={13} fill="currentColor" />}
          {status === "Analyzing" ? "Analyzing…" : "Analyze"}
        </button>
      </div>
    </header>
  );
}
