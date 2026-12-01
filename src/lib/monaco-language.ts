import type { Monaco } from "@monaco-editor/react";
export const LANGUAGE_ID = "comp-language";
export function configureLanguage(monaco: Monaco) {
  if (!monaco.languages.getLanguages().some((lang: { id: string }) => lang.id === LANGUAGE_ID)) {
    monaco.languages.register({ id: LANGUAGE_ID, extensions: [".comp"], aliases: ["Comp Language"] });
    monaco.languages.setLanguageConfiguration(LANGUAGE_ID, {
      comments: { lineComment: "//", blockComment: ["/*", "*/"] }, brackets: [["{", "}"], ["[", "]"], ["(", ")"]],
      autoClosingPairs: [{ open: "{", close: "}" }, { open: "[", close: "]" }, { open: "(", close: ")" }, { open: '"', close: '"', notIn: ["string", "comment"] }],
      indentationRules: { increaseIndentPattern: /^.*\{[^}"']*$/, decreaseIndentPattern: /^\s*\}/ },
    });
    monaco.languages.setMonarchTokensProvider(LANGUAGE_ID, {
      defaultToken: "", tokenPostfix: ".comp", types: ["Int", "Float", "Boolean", "String", "Void"],
      keywords: ["if", "else", "while", "for", "return"], io: ["cin", "cout"], literals: ["true", "false"],
      tokenizer: {
        root: [
          [/\/\//, "comment", "@linecomment"], [/\/\*/, "comment", "@comment"],
          [/[a-zA-Z_][\w]*/, { cases: { "@types": "type", "@keywords": "keyword", "@io": "predefined", "@literals": "constant", "@default": "identifier" } }],
          [/\d+\.\d+([eE][+-]?\d+)?/, "number.float"], [/\d+/, "number"],
          [/"/, "string", "@string"], [/[{}()[\]]/, "@brackets"], [/[;,.]/, "delimiter"],
          [/[+\-*\/%=<>!&|^~?:]+/, "operator"], [/\s+/, "white"],
        ],
        string: [[/[^\\"]+/, "string"], [/\\./, "string.escape"], [/"/, "string", "@pop"]],
        comment: [[/[^/*]+/, "comment"], [/\*\//, "comment", "@pop"], [/[/*]/, "comment"]],
        linecomment: [[/.*$/, "comment", "@pop"]],
      },
    });
  }
  monaco.editor.defineTheme("compiler-dark", {
    base: "vs-dark", inherit: true,
    rules: [ { token: "comment", foreground: "636C75", fontStyle: "italic" }, { token: "type", foreground: "B6D68E" }, { token: "keyword", foreground: "C39AE8" }, { token: "predefined", foreground: "E1BE83" }, { token: "constant", foreground: "C39AE8" }, { token: "number", foreground: "D7AB7C" }, { token: "string", foreground: "AAD095" }, { token: "identifier", foreground: "D6DBE1" }, { token: "operator", foreground: "9EB1C7" } ],
    colors: { "editor.background": "#14171b", "editor.foreground": "#d6dbe1", "editorLineNumber.foreground": "#515961", "editorLineNumber.activeForeground": "#a4afba", "editor.lineHighlightBackground": "#1b1f25", "editor.selectionBackground": "#34452d", "editorCursor.foreground": "#b8f36a", "editorIndentGuide.background1": "#252b32", "editorGutter.background": "#14171b", "editorWidget.background": "#1c2127", "editorError.foreground": "#f18787", "editorWarning.foreground": "#e7bc72", "scrollbarSlider.background": "#3b42464a", "minimap.background": "#14171b" },
  });
}
