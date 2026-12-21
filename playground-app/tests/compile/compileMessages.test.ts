import { describe, expect, it } from "vitest";
import {
  parseCompileRequest,
  parseCompileResponse,
} from "../../src/lib/compile/compileMessages";

describe("compileMessages", () => {
  it("accepts a valid compile request/response", () => {
    const req = parseCompileRequest({
      type: "compile",
      id: 1,
      source: "fn x() {}",
      compilerUrl: "http://localhost/capylang.wasm",
    });
    expect(req).toBeTruthy();
    expect(req!.id).toBe(1);

    const res = parseCompileResponse({
      type: "result",
      id: 1,
      ok: true,
      exitCode: 0,
      stdout: "",
      stderr: "",
      wasm: new ArrayBuffer(0),
      ms: 12,
    });
    expect(res).toBeTruthy();
    expect(res!.ok).toBe(true);
  });

  it("rejects malformed compile messages", () => {
    expect(parseCompileRequest({ type: "compile", id: 1 })).toBeNull();
    expect(parseCompileResponse({ type: "result", id: 1, ok: true })).toBeNull();
    expect(parseCompileResponse({ type: "result", id: "1", ok: true })).toBeNull();
  });
});
