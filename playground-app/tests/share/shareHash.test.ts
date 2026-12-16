import { describe, expect, it } from "vitest";
import {
  decodeShareHash,
  encodeShareHash,
  encodeShareUrl,
  SHARE_URL_SOFT_LIMIT,
} from "../../src/lib/share/shareHash";

describe("shareHash", () => {
  it("round-trips source through #code= deflate-raw payload", async () => {
    const source = `fn main() {\n  print_s("hello 😀\\n");\n}\n`;
    const hash = await encodeShareHash(source);
    expect(hash.startsWith("#code=")).toBe(true);
    const payload = hash.slice("#code=".length);
    expect(payload).not.toMatch(/[+/=]/);
    const decoded = await decodeShareHash(hash);
    expect(decoded).toBe(source);
  });

  it("accepts hash without leading #", async () => {
    const source = "include \"/lib/wasi.capy\"\n";
    const hash = await encodeShareHash(source);
    expect(await decodeShareHash(hash.slice(1))).toBe(source);
  });

  it("returns null for empty / unknown / corrupt hashes", async () => {
    expect(await decodeShareHash("")).toBeNull();
    expect(await decodeShareHash("#")).toBeNull();
    expect(await decodeShareHash("#other=abc")).toBeNull();
    expect(await decodeShareHash("#code=")).toBeNull();
    expect(await decodeShareHash("#code=not-valid-base64!!!")).toBeNull();
    expect(await decodeShareHash("#code=aaaa")).toBeNull();
  });

  it("reports soft limit for poorly compressible large payloads", async () => {
    // Unique lines resist deflate; "xxxx…" would shrink far below the soft limit.
    const huge = Array.from({ length: 8_000 }, (_, i) => `let v${i} = ${i * 7919};\n`).join(
      "",
    );
    const result = await encodeShareUrl(huge, "https://example.test/playground/");
    expect(result.hash.startsWith("#code=")).toBe(true);
    expect(result.urlLength).toBeGreaterThan(SHARE_URL_SOFT_LIMIT);
    expect(result.overSoftLimit).toBe(true);
    expect(await decodeShareHash(result.hash)).toBe(huge);
  });
});
