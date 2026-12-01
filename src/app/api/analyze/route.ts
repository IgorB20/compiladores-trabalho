import { NextResponse } from "next/server";
import { MAX_CODE_BYTES, runCompiler, RunnerError } from "@/lib/compiler/compiler-runner";
import { AdapterError } from "@/lib/compiler/compiler-adapter";
export const runtime = "nodejs";
export const dynamic = "force-dynamic";

const MAX_BODY_BYTES = MAX_CODE_BYTES * 6 + 2048; // JSON escaping can expand source characters sixfold.

async function readBody(request: Request): Promise<unknown> {
  const reader = request.body?.getReader();
  if (!reader) throw new RunnerError("Request body is required.", 400);
  let size = 0;
  const chunks: Uint8Array[] = [];
  try {
    while (true) { const { value, done } = await reader.read(); if (done) break; size += value.byteLength; if (size > MAX_BODY_BYTES) { await reader.cancel(); throw new RunnerError("Request body is too large.", 413); } chunks.push(value); }
    return JSON.parse(Buffer.concat(chunks).toString("utf8"));
  } catch (error) { if (error instanceof RunnerError) throw error; throw new RunnerError("Invalid JSON request.", 400); }
  finally { reader.releaseLock(); }
}

export async function POST(request: Request) {
  try {
    const data = await readBody(request);
    if (typeof data !== "object" || !data || !("code" in data) || typeof data.code !== "string" || !("filename" in data) || typeof data.filename !== "string" || data.filename.length > 128 || !/^[a-zA-Z0-9_. -]+\.comp$/.test(data.filename)) throw new RunnerError("Provide code and a valid .comp filename (max. 128 characters).", 400);
    const scenario = "demoScenario" in data ? data.demoScenario : undefined;
    if (scenario !== undefined && scenario !== "success" && scenario !== "error") throw new RunnerError("Unknown demo scenario.", 400);
    const result = await runCompiler({ code: data.code, filename: data.filename, demoScenario: scenario });
    return NextResponse.json(result, { headers: { "Cache-Control": "no-store" } });
  } catch (error) {
    const status = error instanceof RunnerError ? error.status : error instanceof AdapterError ? 502 : 500;
    return NextResponse.json({ error: error instanceof RunnerError || error instanceof AdapterError ? error.message : "Unable to complete analysis." }, { status });
  }
}
