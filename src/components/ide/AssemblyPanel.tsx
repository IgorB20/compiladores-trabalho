"use client";

import { useState } from "react";
import { Check, Copy, Download } from "lucide-react";
import type { AnalysisResult } from "@/types/compiler";
import { EmptyPanel } from "./ResultPanels";

export default function AssemblyPanel({ result, error, stale }: { result?: AnalysisResult; error?: string; stale: boolean }) {
  const [copiedAssembly, setCopiedAssembly] = useState<string | null>(null);
  const [copyError, setCopyError] = useState(false);

  if (error) return <EmptyPanel title="Assembly unavailable" description={error} />;
  if (!result) return <EmptyPanel title="Generated assembly" description="Run Analyze to see the assembly returned by your C++ compiler." />;
  if (stale) return <EmptyPanel title="Analyze your changes" description="Run Analyze again to generate assembly for the current source." />;
  if (!result.success || !result.validated) return <EmptyPanel title="Assembly unavailable" description="The compiler must complete successfully before assembly can be displayed." />;
  const assembly = result.assembly;
  if (!assembly?.trim()) return <EmptyPanel title="No assembly returned" description="Your analyzer must send an assembly string in its JSON response. Rebuild the C++ executable with the updated driver." />;

  async function copy() {
    try {
      await navigator.clipboard.writeText(assembly!);
      setCopiedAssembly(assembly);
      setCopyError(false);
    } catch {
      setCopyError(true);
    }
  }

  function download() {
    const url = URL.createObjectURL(new Blob([assembly!], { type: "text/plain;charset=utf-8" }));
    const link = document.createElement("a");
    link.href = url;
    link.download = result?.mode === "demo" ? "demo.asm" : "program.asm";
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(url), 0);
  }

  const copied = copiedAssembly === assembly;
  return (
    <div className="assembly-panel">
      <div className="assembly-toolbar">
        <span>{result.mode === "demo" ? "demo.asm · sample data" : "program.asm"}</span>
        <div>
          <button onClick={copy} aria-label="Copy assembly">{copied ? <Check size={13} /> : <Copy size={13} />}{copied ? "Copied" : "Copy"}</button>
          <button onClick={download} aria-label="Download assembly"><Download size={13} />Download .asm</button>
        </div>
      </div>
      {copyError && <p className="panel-note" role="alert">Unable to copy. Select the assembly text or download the .asm file.</p>}
      <pre className="assembly-code" aria-label="Generated assembly" tabIndex={0}><code>{assembly}</code></pre>
      <span className="sr-only" role="status">{copied ? "Assembly copied to clipboard" : ""}</span>
    </div>
  );
}
