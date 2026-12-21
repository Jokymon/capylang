import { WasiPreview1 } from "../compile/easywasm_wasi.js";
import { bindWasiImports, extractExitCode } from "../wasiHelpers.js";
import { formatRuntimeError } from "./formatRuntimeError.js";

export type RunWasmResult = {
  ok: boolean;
  exitCode: number;
  stdout: string;
  stderr: string;
};

/** Run a Capylang-generated WASI module (CLI only). */
export async function runWasm(
  wasmBytes: Uint8Array | ArrayBuffer,
): Promise<RunWasmResult> {
  const bytes = wasmBytes instanceof Uint8Array ? wasmBytes : new Uint8Array(wasmBytes);

  let stdout = "";
  let stderr = "";
  const decoder = new TextDecoder();

  const wasi = new WasiPreview1({
    args: ["program.wasm"],
    env: {},
  });
  wasi.stdout = (buf: BufferSource) => {
    stdout += decoder.decode(buf);
  };
  wasi.stderr = (buf: BufferSource) => {
    stderr += decoder.decode(buf);
  };

  const importObject: WebAssembly.Imports = {
    wasi_snapshot_preview1: bindWasiImports(wasi),
  };

  let instance: WebAssembly.Instance;
  try {
    const mod = await WebAssembly.compile(bytes as BufferSource);
    const unsupported = WebAssembly.Module.imports(mod)
      .filter((imp) => imp.module !== "wasi_snapshot_preview1")
      .map((imp) => `${imp.module}::${imp.name}`);
    if (unsupported.length > 0) {
      return {
        ok: false,
        exitCode: 1,
        stdout,
        stderr: `Unsupported host imports: ${unsupported.join(", ")}\n(This playground only supports wasi_snapshot_preview1 CLI modules.)`,
      };
    }
    instance = await WebAssembly.instantiate(mod, importObject);
  } catch (err) {
    console.error("[runWasm] instantiate error (raw)", err);
    stderr += (stderr ? "\n" : "") + formatRuntimeError(err, bytes);
    return { ok: false, exitCode: 1, stdout, stderr };
  }

  const exportsObj = instance.exports as {
    _start?: unknown;
    _initialize?: unknown;
  };
  if (
    typeof exportsObj._start !== "function" &&
    typeof exportsObj._initialize !== "function"
  ) {
    return {
      ok: false,
      exitCode: 1,
      stdout,
      stderr: "Module has no exported _start or _initialize entry point.",
    };
  }

  let exitCode = 0;
  try {
    exitCode = wasi.start(instance.exports);
  } catch (err) {
    const code = extractExitCode(err);
    if (code !== null) {
      exitCode = code;
    } else {
      console.error("[runWasm] RuntimeError (raw)", err);
      stderr += (stderr ? "\n" : "") + formatRuntimeError(err, bytes);
      return { ok: false, exitCode: 1, stdout, stderr };
    }
  }

  return {
    ok: exitCode === 0,
    exitCode,
    stdout,
    stderr,
  };
}
