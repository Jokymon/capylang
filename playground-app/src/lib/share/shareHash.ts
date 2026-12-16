/**
 * URL-hash sharing: UTF-8 -> deflate-raw -> base64url -> `#code=<payload>`.
 * Fragment stays client-side
 */

const CODE_PREFIX = "code=";

/** Soft warning: Firefox address-bar / share UX gets awkward past ~65k*/
export const SHARE_URL_SOFT_LIMIT = 32_000;

export type ShareEncodeResult = {
  hash: string;
  urlLength: number;
  overSoftLimit: boolean;
};

function bytesToBase64Url(bytes: Uint8Array): string {
  let binary = "";
  const chunk = 0x8000;
  for (let i = 0; i < bytes.length; i += chunk) {
    binary += String.fromCharCode(...bytes.subarray(i, i + chunk));
  }
  return btoa(binary)
    .replace(/\+/g, "-")
    .replace(/\//g, "_")
    .replace(/=+$/, "");
}

function base64UrlToBytes(value: string): Uint8Array {
  let base64 = value.replace(/-/g, "+").replace(/_/g, "/");
  const pad = (4 - (base64.length % 4)) % 4;
  if (pad) base64 += "=".repeat(pad);
  const binary = atob(base64);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i++) {
    bytes[i] = binary.charCodeAt(i);
  }
  return bytes;
}

async function readAll(
  stream: ReadableStream<Uint8Array>,
): Promise<Uint8Array> {
  const reader = stream.getReader();
  const chunks: Uint8Array[] = [];
  let total = 0;
  for (;;) {
    const { done, value } = await reader.read();
    if (done) break;
    chunks.push(value);
    total += value.length;
  }
  if (chunks.length === 1) return chunks[0];
  const out = new Uint8Array(total);
  let offset = 0;
  for (const c of chunks) {
    out.set(c, offset);
    offset += c.length;
  }
  return out;
}

/** Copy into an ArrayBuffer-backed view */
function toArrayBufferBytes(data: Uint8Array): Uint8Array<ArrayBuffer> {
  return new Uint8Array(data);
}

async function deflateRaw(data: Uint8Array): Promise<Uint8Array> {
  const cs = new CompressionStream("deflate-raw");
  const writer = cs.writable.getWriter();
  const writeDone = writer
    .write(toArrayBufferBytes(data))
    .then(() => writer.close())
    .catch(() => {});
  const compressed = await readAll(cs.readable);
  await writeDone;
  return compressed;
}

async function inflateRaw(data: Uint8Array): Promise<Uint8Array> {
  const ds = new DecompressionStream("deflate-raw");
  const writer = ds.writable.getWriter();
  const writeDone = writer
    .write(toArrayBufferBytes(data))
    .then(() => writer.close())
    .catch(() => {});
  try {
    const inflated = await readAll(ds.readable);
    await writeDone;
    return inflated;
  } catch (err) {
    await writeDone;
    throw err;
  }
}

/** Build `#code=<payload>` for the given source*/
export async function encodeShareHash(source: string): Promise<string> {
  const utf8 = new TextEncoder().encode(source);
  const compressed = await deflateRaw(utf8);
  return `#${CODE_PREFIX}${bytesToBase64Url(compressed)}`;
}

/**
 * Decode a location.hash value
 * Returns null on empty / unknown / corrupt payloads.
 */
export async function decodeShareHash(
  hash: string,
): Promise<string | null> {
  const raw = hash.startsWith("#") ? hash.slice(1) : hash;
  if (!raw.startsWith(CODE_PREFIX)) return null;
  const payload = raw.slice(CODE_PREFIX.length);
  if (!payload) return null;
  try {
    const compressed = base64UrlToBytes(payload);
    const utf8 = await inflateRaw(compressed);
    return new TextDecoder("utf-8", { fatal: true }).decode(utf8);
  } catch {
    return null;
  }
}

/** Encode source and report soft length relative to a base URL */
export async function encodeShareUrl(
  source: string,
  baseUrl: string,
): Promise<ShareEncodeResult> {
  const hash = await encodeShareHash(source);
  const url = `${baseUrl.replace(/#.*$/, "")}${hash}`;
  return {
    hash,
    urlLength: url.length,
    overSoftLimit: url.length > SHARE_URL_SOFT_LIMIT,
  };
}
