/** True when a worker/cancel path rejected with AbortError. */
export function isAbort(err: unknown): boolean {
  return err instanceof DOMException
    ? err.name === "AbortError"
    : typeof err === "object" &&
        err !== null &&
        "name" in err &&
        (err as { name?: string }).name === "AbortError";
}

/** Format an unknown throw for the output panes. */
export function formatCaught(err: unknown): string {
  const e = err as { name?: string; message?: string };
  const name = e?.name || "Error";
  const message = (e?.message || String(err)).trim() || name;
  return `[${name}] ${message}`;
}
