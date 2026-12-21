import { describe, expect, it } from "vitest";
import {
  EMPTY_OUTPUT,
  formatStatusText,
  outputAfterRun,
  outputFromCancel,
  outputFromCaught,
  outputFromCompileFailure,
  outputFromCompileOk,
} from "../src/lib/runSession";

describe("runSession", () => {
  it("formats status lines", () => {
    expect(formatStatusText("OK", "trap")).toBe("compile: OK\nruntime: trap");
    expect(formatStatusText("", "")).toBe("");
  });

  it("maps compile failure and success", () => {
    expect(
      outputFromCompileFailure({
        ok: false,
        exitCode: 1,
        stdout: "",
        stderr: "parse error",
        wasm: null,
        ms: 12,
      }),
    ).toMatchObject({
      compileStatus: "failed (exit 1, 12 ms)",
      runtimeStatus: "skipped",
      compilerLog: "parse error",
    });

    expect(
      outputFromCompileOk({
        ok: true,
        exitCode: 0,
        stdout: "",
        stderr: "warn",
        wasm: new Uint8Array([1]),
        ms: 9,
      }),
    ).toMatchObject({
      compileStatus: "OK (9 ms)",
      runtimeStatus: "…",
      compilerLog: "warn",
    });
  });

  it("keeps compile fields when applying run result", () => {
    const compile = outputFromCompileOk({
      ok: true,
      exitCode: 0,
      stdout: "",
      stderr: "",
      wasm: new Uint8Array([1]),
      ms: 3,
    });
    const next = outputAfterRun(compile, {
      ok: false,
      exitCode: 1,
      stdout: "hi",
      stderr: "wasm trap: unreachable",
    });
    expect(next.compileStatus).toBe("OK (3 ms)");
    expect(next.stdoutLog).toBe("hi");
    expect(next.runtimeStatus).toBe("trap");
  });

  it("maps cancel and caught errors without wiping run-phase compile state", () => {
    const current = {
      ...EMPTY_OUTPUT,
      compileStatus: "OK (1 ms)",
      compilerLog: "",
      stdoutLog: "partial",
    };
    expect(outputFromCancel("run", current)).toMatchObject({
      compileStatus: "OK (1 ms)",
      runtimeStatus: "cancelled",
      runtimeLog: "(cancelled)",
      stdoutLog: "partial",
    });
    expect(outputFromCaught(new Error("boom"), "run", current)).toMatchObject({
      compileStatus: "OK (1 ms)",
      runtimeStatus: "error",
      runtimeLog: "[Error] boom",
      stdoutLog: "partial",
    });
  });
});
