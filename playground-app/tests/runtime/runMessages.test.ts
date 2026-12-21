import { describe, expect, it } from "vitest";
import {
  parseRunRequest,
  parseRunResponse,
} from "../../src/lib/runtime/runMessages";

describe("runMessages", () => {
  it("accepts a valid run request/response", () => {
    const req = parseRunRequest({
      type: "run",
      id: 2,
      wasm: new ArrayBuffer(4),
    });
    expect(req).toBeTruthy();
    expect(req!.id).toBe(2);

    const res = parseRunResponse({
      type: "result",
      id: 2,
      ok: false,
      exitCode: 1,
      stdout: "",
      stderr: "trap",
    });
    expect(res).toBeTruthy();
    expect(res!.exitCode).toBe(1);
  });

  it("rejects malformed run messages", () => {
    expect(parseRunRequest({ type: "run", id: 1, wasm: new Uint8Array(1) })).toBeNull();
    expect(parseRunResponse({ type: "result", id: 1 })).toBeNull();
  });
});
