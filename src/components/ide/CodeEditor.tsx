"use client";
import { useEffect, useRef, useState } from "react";
import Editor, { loader, type Monaco, type OnMount } from "@monaco-editor/react";
import type { editor } from "monaco-editor";
import { configureLanguage, LANGUAGE_ID } from "@/lib/monaco-language";
import type { Diagnostic } from "@/types/compiler";
loader.config({ paths: { vs: "/monaco/vs" } });
export interface EditorTarget { line: number; column: number; nonce: number }
export default function CodeEditor({ code, onChange, diagnostics, target }: { code: string; onChange: (value: string) => void; diagnostics: Diagnostic[]; target: EditorTarget | null }) {
  const editorRef = useRef<editor.IStandaloneCodeEditor | null>(null), monacoRef = useRef<Monaco | null>(null);
  const [ready, setReady] = useState(false), [loadFailed, setLoadFailed] = useState(false);
  useEffect(() => { loader.init().catch(() => setLoadFailed(true)); }, []);
  const mount: OnMount = (instance, monaco) => {
    editorRef.current = instance; monacoRef.current = monaco; setReady(true);
    instance.focus();
  };
  useEffect(() => {
    const monaco = monacoRef.current, model = editorRef.current?.getModel();
    if (!monaco || !model || !ready) return;
    monaco.editor.setModelMarkers(model, "compiler", diagnostics.filter(d => d.line).map(d => {
      const line = Math.min(d.line!, model.getLineCount());
      const column = Math.min(d.column ?? 1, model.getLineMaxColumn(line));
      const word = model.getWordAtPosition({ lineNumber: line, column });
      return { severity: d.severity === "error" ? monaco.MarkerSeverity.Error : d.severity === "warning" ? monaco.MarkerSeverity.Warning : monaco.MarkerSeverity.Info, message: `[${d.phase}] ${d.message}`, startLineNumber: line, endLineNumber: line, startColumn: column, endColumn: word?.endColumn ?? column + 1 };
    }));
    const decorations = editorRef.current!.createDecorationsCollection(diagnostics.filter(d => d.line).map(d => ({ range: new monaco.Range(d.line!, 1, d.line!, 1), options: { isWholeLine: true, className: d.severity === "error" ? "editor-error-line" : "editor-warning-line", glyphMarginClassName: d.severity === "error" ? "error-glyph" : "warning-glyph" } })));
    return () => { monaco.editor.setModelMarkers(model, "compiler", []); decorations.clear(); };
  }, [diagnostics, ready]);
  useEffect(() => {
    const instance = editorRef.current;
    if (!instance || !target || !ready) return;
    const model = instance.getModel();
    const lineNumber = Math.max(1, Math.min(target.line, model?.getLineCount() ?? 1));
    const column = Math.max(1, Math.min(target.column, model?.getLineMaxColumn(lineNumber) ?? 1));
    instance.setPosition({ lineNumber, column }); instance.revealPositionInCenter({ lineNumber, column }); instance.focus();
  }, [target, ready]);
  if (loadFailed) return <div className="editor-loading">Unable to load editor. Run npm install to restore local Monaco assets, then reload.</div>;
  return <Editor path="inmemory://source" language={LANGUAGE_ID} theme="compiler-dark" value={code} beforeMount={configureLanguage} onMount={mount} onChange={value => onChange(value ?? "")} loading={<div className="editor-loading"><span className="pulse-dot"/>Preparing your editor…</div>} options={{ fontSize: 13, lineHeight: 25, fontFamily: "'SFMono-Regular', Consolas, 'Liberation Mono', monospace", fontLigatures: true, minimap: { enabled: false }, padding: { top: 20, bottom: 20 }, automaticLayout: true, scrollBeyondLastLine: false, glyphMargin: true, lineNumbersMinChars: 3, renderLineHighlight: "all", smoothScrolling: true, cursorBlinking: "smooth", tabSize: 4, insertSpaces: true, autoIndent: "full", autoClosingBrackets: "always", autoClosingQuotes: "always", bracketPairColorization: { enabled: true }, wordWrap: "off", overviewRulerBorder: false, hideCursorInOverviewRuler: true, scrollbar: { verticalScrollbarSize: 8, horizontalScrollbarSize: 8 } }}/>;
}
