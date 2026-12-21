import type { CompileResult } from "./compile/compileClient";
import type { RunResult } from "./runtime/runClient";
import { formatCaught } from "./errors";

export type SessionPhase = "idle" | "compile" | "run";

export type OutputSnapshot = {
  stdoutLog: string;
  compilerLog: string;
  runtimeLog: string;
  compileStatus: string;
  runtimeStatus: string;
};

export const EMPTY_OUTPUT: OutputSnapshot = {
  stdoutLog: "",
  compilerLog: "",
  runtimeLog: "",
  compileStatus: "",
  runtimeStatus: "",
};

export const COMPILING_OUTPUT: OutputSnapshot = {
  ...EMPTY_OUTPUT,
  compileStatus: "…",
  compilerLog:
    "Compiling…\n(first run loads capylang.wasm, may take a few seconds)",
};

export function formatStatusText(
  compileStatus: string,
  runtimeStatus: string,
): string {
  return [
    compileStatus ? `compile: ${compileStatus}` : "",
    runtimeStatus ? `runtime: ${runtimeStatus}` : "",
  ]
    .filter(Boolean)
    .join("\n");
}

export function outputFromCompileFailure(result: CompileResult): OutputSnapshot {
  const bits = [
    result.stderr.trim() || "(no compiler stderr)",
    result.stdout.trim() ? `stdout:\n${result.stdout.trim()}` : "",
  ].filter(Boolean);
  return {
    stdoutLog: "",
    compilerLog: bits.join("\n\n"),
    runtimeLog: "",
    compileStatus: `failed (exit ${result.exitCode}, ${result.ms} ms)`,
    runtimeStatus: "skipped",
  };
}

/** Compile succeeded; runtime about to start. */
export function outputFromCompileOk(result: CompileResult): OutputSnapshot {
  return {
    stdoutLog: "",
    compilerLog: result.stderr.trim(),
    runtimeLog: "",
    compileStatus: `OK (${result.ms} ms)`,
    runtimeStatus: "…",
  };
}

/** Apply a run result while keeping compile status/log from `compile`. */
export function outputAfterRun(
  compile: OutputSnapshot,
  result: RunResult,
): OutputSnapshot {
  const out = result.stdout.trimEnd();
  const err = result.stderr.trim();
  if (result.ok) {
    return {
      ...compile,
      stdoutLog: out.length > 0 ? out : "(no output)",
      runtimeLog: "",
      runtimeStatus: `OK (exit ${result.exitCode})`,
    };
  }
  return {
    ...compile,
    stdoutLog: out,
    runtimeLog: err || `exit ${result.exitCode}`,
    runtimeStatus: err.includes("trap:")
      ? "trap"
      : `failed (exit ${result.exitCode})`,
  };
}

export function outputFromCaught(
  err: unknown,
  phase: SessionPhase,
  current: OutputSnapshot = EMPTY_OUTPUT,
): OutputSnapshot {
  const text = formatCaught(err);
  if (phase === "compile") {
    return {
      stdoutLog: "",
      compilerLog: text,
      runtimeLog: "",
      compileStatus: "error",
      runtimeStatus: "skipped",
    };
  }
  return {
    ...current,
    runtimeLog: text,
    runtimeStatus: "error",
  };
}

export function outputFromCancel(
  phase: SessionPhase,
  current: OutputSnapshot,
): OutputSnapshot {
  if (phase === "compile" || current.compilerLog.startsWith("Compiling")) {
    return {
      stdoutLog: "",
      compilerLog: "(cancelled)",
      runtimeLog: "",
      compileStatus: "cancelled",
      runtimeStatus: "",
    };
  }
  return {
    ...current,
    runtimeStatus: "cancelled",
    runtimeLog: current.runtimeLog || "(cancelled)",
  };
}
