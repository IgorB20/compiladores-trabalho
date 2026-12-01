"use client";

import dynamic from "next/dynamic";
import { useCallback, useEffect, useRef, useState } from "react";
import { LoaderCircle } from "lucide-react";
import TopBar from "./TopBar";
import ResultsPanel, { type PanelTab } from "./ResultsPanel";
import type { EditorTarget } from "./CodeEditor";
import type { AnalysisResult, AnalysisStatus, DemoScenario, Diagnostic } from "@/types/compiler";
import { ERROR_CODE, SUCCESS_CODE } from "@/lib/compiler/examples";

const CodeEditor = dynamic(() => import("./CodeEditor"), {
  ssr: false,
  loading: () => <div className="editor-loading"><LoaderCircle size={16} className="spin" />Loading editor…</div>,
});
const STORAGE_KEY = "compiler-ide.source.v1";
const NO_DIAGNOSTICS: Diagnostic[] = [];
interface StoredResult { code: string; result?: AnalysisResult; error?: string }

export default function IDELayout({ mode }: { mode: "demo" | "real" }) {
  const [code, setCode] = useState(SUCCESS_CODE);
  const [hydrated, setHydrated] = useState(false);
  const [storageError, setStorageError] = useState(false);
  const [stored, setStored] = useState<StoredResult>();
  const [running, setRunning] = useState(false);
  const [scenario, setScenario] = useState<DemoScenario>("success");
  const [tab, setTab] = useState<PanelTab>("Console");
  const [panelHeight, setPanelHeight] = useState(280);
  const [maxPanelHeight, setMaxPanelHeight] = useState(500);
  const [collapsed, setCollapsed] = useState(false);
  const [target, setTarget] = useState<EditorTarget | null>(null);
  const busyRef = useRef(false);
  const mainRef = useRef<HTMLDivElement>(null);
  const result = stored?.result;
  const stale = !!stored && stored.code !== code;
  const status: AnalysisStatus = running ? "Analyzing"
    : stale || !stored ? "Idle"
    : stored.error ? "Error"
    : !result?.validated ? "Unverified"
    : result.success ? "Success" : "Error";

  useEffect(() => {
    try {
      const saved = localStorage.getItem(STORAGE_KEY);
      if (saved !== null) {
        // Restore browser-only state after hydration, keeping server markup deterministic.
        // eslint-disable-next-line react-hooks/set-state-in-effect
        setCode(saved);
      } else {
        // Recover the previously active text without changing the old saved workspace.
        const previous = localStorage.getItem("compiler-ide.workspace.v1");
        if (previous) {
          const data = JSON.parse(previous);
          if (Array.isArray(data?.files)) {
            const active = data.files.find((file: { id?: unknown } | null) => file?.id === data.activeId) ?? data.files[0];
            if (typeof active?.code === "string") setCode(active.code);
          }
        }
      }
    } catch { setStorageError(true); }
    setHydrated(true);
  }, []);

  useEffect(() => {
    if (!hydrated) return;
    try { localStorage.setItem(STORAGE_KEY, code); }
    // A browser storage failure must be visible to avoid silently losing edits.
    // eslint-disable-next-line react-hooks/set-state-in-effect
    catch { setStorageError(true); }
  }, [code, hydrated]);

  useEffect(() => {
    const main = mainRef.current;
    if (!main) return;
    const observer = new ResizeObserver(([entry]) => {
      const maximum = Math.max(150, entry.contentRect.height - 200);
      setMaxPanelHeight(maximum);
      setPanelHeight(value => Math.min(value, maximum));
    });
    observer.observe(main);
    return () => observer.disconnect();
  }, []);

  const analyze = useCallback(async () => {
    if (busyRef.current) return;
    busyRef.current = true;
    const snapshot = code;
    setRunning(true);
    setTab("Console");
    setCollapsed(false);
    try {
      const response = await fetch("/api/analyze", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ code: snapshot, filename: "main.comp", demoScenario: scenario }),
      });
      const data = await response.json();
      if (!response.ok) throw new Error(data.error || "The analyzer could not complete this request.");
      setStored({ code: snapshot, result: data });
      if (data.success && data.assembly?.trim()) setTab("Assembly");
    } catch (error) {
      setStored({ code: snapshot, error: error instanceof Error ? error.message : "Analysis failed. Please try again." });
    } finally {
      busyRef.current = false;
      setRunning(false);
    }
  }, [code, scenario]);

  useEffect(() => {
    const onKey = (event: KeyboardEvent) => {
      if ((event.metaKey || event.ctrlKey) && event.key === "Enter") {
        event.preventDefault();
        event.stopPropagation();
        void analyze();
      }
    };
    window.addEventListener("keydown", onKey, true);
    return () => window.removeEventListener("keydown", onKey, true);
  }, [analyze]);

  function resizePanel(event: React.PointerEvent<HTMLElement>) {
    const element = event.currentTarget;
    element.setPointerCapture(event.pointerId);
    const start = event.clientY;
    const original = collapsed ? 43 : panelHeight;
    const move = (pointer: PointerEvent) => {
      setCollapsed(false);
      setPanelHeight(Math.max(150, Math.min(maxPanelHeight, original + start - pointer.clientY)));
    };
    const end = () => {
      element.removeEventListener("pointermove", move);
      element.removeEventListener("pointerup", end);
      element.removeEventListener("pointercancel", end);
    };
    element.addEventListener("pointermove", move);
    element.addEventListener("pointerup", end);
    element.addEventListener("pointercancel", end);
  }

  const navigate = (diagnostic: Diagnostic) => {
    if (diagnostic.line) setTarget({ line: diagnostic.line, column: diagnostic.column ?? 1, nonce: Date.now() });
  };
  const markers = !stale && result && (result.mode === "real" || code === (result.success ? SUCCESS_CODE : ERROR_CODE))
    ? result.diagnostics : NO_DIAGNOSTICS;

  return (
    <div className="ide-shell">
      <TopBar status={status} mode={mode} scenario={scenario} onScenario={setScenario} onAnalyze={() => void analyze()} />
      {storageError && <p className="storage-notice" role="alert">Unable to save locally. Keep a copy of your code before closing this page.</p>}
      <main className="main-workspace" ref={mainRef}>
        <div className="editor-area" aria-label="Source editor">
          <CodeEditor code={code} onChange={setCode} diagnostics={markers} target={target} />
        </div>
        <div
          className="panel-resizer"
          role="separator"
          tabIndex={0}
          aria-label="Resize results panel"
          aria-orientation="horizontal"
          aria-valuemin={150}
          aria-valuemax={maxPanelHeight}
          aria-valuenow={panelHeight}
          onPointerDown={resizePanel}
          onKeyDown={event => {
            if (["ArrowUp", "ArrowDown"].includes(event.key)) {
              event.preventDefault();
              setCollapsed(false);
              setPanelHeight(value => Math.max(150, Math.min(maxPanelHeight, value + (event.key === "ArrowUp" ? 25 : -25))));
            }
          }}
        ><span /></div>
        <ResultsPanel
          result={result} error={stored?.error} tab={tab}
          onTab={value => { setTab(value); setCollapsed(false); }}
          height={panelHeight} collapsed={collapsed} onCollapse={() => setCollapsed(!collapsed)}
          onNavigate={navigate} stale={stale}
        />
      </main>
    </div>
  );
}
