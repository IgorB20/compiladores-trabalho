import IDELayout from "@/components/ide/IDELayout";
export const dynamic = "force-dynamic";
export const runtime = "nodejs";
export default function Page() { const mode = process.env.ANALYZER_BIN?.trim() ? "real" : "demo"; return <IDELayout mode={mode} />; }
