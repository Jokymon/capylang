# Capylang Playground App

Client-only Capylang playground (Svelte 5 + Vite + TypeScript).

## Quick start

```bash
cd playground-app
# once: copy ../build/capylang.wasm to public/capylang.wasm
npm install
npm run dev
```

Open the URL Vite prints (http://localhost:5173/). Click **Run**.

```bash
npm test         # Vitest; needs public/capylang.wasm
npm run test:watch
npm run check
npm run probe    # scan ../examples/*.capy
```

## Layout

| Path | Role |
|---|---|
| `src/App.svelte` | Header actions + Run/Stop/Share orchestration |
| `src/lib/ui/` | Editor, Console, Workspace, ExamplesMenu, clipboard |
| `src/lib/editor/` | Capylang CodeMirror StreamLanguage |
| `src/lib/compile/` | Worker + MemoryFS + `capylang.wasm` host |
| `src/lib/runtime/` | WASI CLI run, trap formatting, name-section lookup |
| `src/lib/share/` | URL-hash encode/decode + share action |
| `src/lib/runSession.ts` | Compile/run/cancel -> output snapshot mapping |
| `src/lib/errors.ts` | Abort detection + caught-error formatting |
| `src/lib/examples.ts` | Example menu sources (`../examples/*.capy`) |
| `src/lib/sample.capy.ts` | Default hello sample |
| `src/lib/wasiHelpers.ts` | Shared WASI import binding / exit-code extract |
| `tests/` | Vitest suite |
| `public/capylang.wasm` | Compiler asset (gitignored) |

## Sharing

**Share** writes the current source into the URL fragment as `#code=` (deflate-raw + base64url) and copies the link. Opening a shared URL loads source only.

## GitHub Pages

CI (`.github/workflows/docs.yml`) builds MkDocs plus this app and deploys:

- Docs: `https://<user>.github.io/<repo>/`
- Playground: `https://<user>.github.io/<repo>/playground/`

Local production build with the same base (repo name `wipro` example):

```bash
# needs public/capylang.wasm
VITE_BASE=/wipro/playground/ npm run build
npm run preview
```
