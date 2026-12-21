import { SAMPLE_CAPY } from "./sample.capy";

export type PlaygroundExample = {
  id: string;
  label: string;
  source: string;
};

export const DEFAULT_EXAMPLE_ID = "default";

const KNOWN_LABELS: Readonly<Record<string, string>> = {
  "ansi_codes": "ANSI escape codes",
  "crash": "Trap backtrace",
  "drawing": "Canvas drawing",
  "example": "Language showcase",
  "u64_demo": "64-bit integers",
  "w4-game": "WASM-4 game",
};

const exampleModules = import.meta.glob<string>("../../../examples/*.capy", {
  query: "?raw",
  import: "default",
  eager: true,
});

function fileIdFromPath(path: string): string {
  const name = path.split(/[\\/]/).pop() ?? path;
  return name.replace(/\.capy$/i, "");
}

export function formatExampleLabel(id: string): string {
  if (id in KNOWN_LABELS) return KNOWN_LABELS[id];
  const words = id.replace(/[-_]+/g, " ").trim();
  if (!words) return "Example";
  return words[0].toUpperCase() + words.slice(1);
}

export function buildPlaygroundExamples(
  modules: Record<string, unknown>,
): PlaygroundExample[] {
  const defaultExample: PlaygroundExample = {
    id: DEFAULT_EXAMPLE_ID,
    label: "Hello Capy",
    source: SAMPLE_CAPY,
  };

  const folderExamples: PlaygroundExample[] = [];
  const seenIds = new Set<string>([DEFAULT_EXAMPLE_ID]);

  for (const [path, mod] of Object.entries(modules)) {
    if (typeof mod !== "string" || mod.trim().length === 0) continue;
    const baseId = fileIdFromPath(path);
    if (!baseId) continue;
    let id = baseId;
    if (seenIds.has(id)) {
      id = `example-${baseId}`;
      if (seenIds.has(id)) continue;
    }
    seenIds.add(id);
    folderExamples.push({
      id,
      label: formatExampleLabel(baseId),
      source: mod,
    });
  }

  folderExamples.sort((a, b) => a.label.localeCompare(b.label));
  return [defaultExample, ...folderExamples];
}

export const PLAYGROUND_EXAMPLES: readonly PlaygroundExample[] =
  buildPlaygroundExamples(exampleModules);

export function findExampleById(id: string): PlaygroundExample | undefined {
  return PLAYGROUND_EXAMPLES.find((ex) => ex.id === id);
}
