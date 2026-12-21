<script lang="ts">
  import { onMount } from "svelte";
  import ExamplesMenu from "./lib/ui/ExamplesMenu.svelte";
  import Workspace from "./lib/ui/Workspace.svelte";
  import { SAMPLE_CAPY } from "./lib/sample.capy";
  import { PLAYGROUND_EXAMPLES, type PlaygroundExample } from "./lib/examples";
  import { compileSource, cancelCompile } from "./lib/compile/compileClient";
  import { runWasmAsync, cancelRun } from "./lib/runtime/runClient";
  import { decodeShareHash } from "./lib/share/shareHash";
  import { shareSourceLink } from "./lib/share/shareAction";
  import { isAbort } from "./lib/errors";
  import {
    COMPILING_OUTPUT,
    EMPTY_OUTPUT,
    formatStatusText,
    outputAfterRun,
    outputFromCancel,
    outputFromCaught,
    outputFromCompileFailure,
    outputFromCompileOk,
    type OutputSnapshot,
    type SessionPhase,
  } from "./lib/runSession";

  let source = $state(SAMPLE_CAPY);
  let stdoutLog = $state("");
  let compilerLog = $state("");
  let runtimeLog = $state("");
  let compileStatus = $state("");
  let runtimeStatus = $state("");
  let busy = $state(false);
  let busyLabel = $state("Run");
  let phase = $state<SessionPhase>("idle");
  let outputOpen = $state(true);
  let examplesOpen = $state(false);
  type Theme = "light" | "dark";
  const THEME_STORAGE_KEY = "capy-playground-theme";

  function getInitialTheme(): Theme {
    if (typeof window === "undefined") return "light";
    try {
      const saved = window.localStorage.getItem(THEME_STORAGE_KEY);
      if (saved === "light" || saved === "dark") return saved;
    } catch {
      // ignore storage errors
    }
    return window.matchMedia?.("(prefers-color-scheme: dark)").matches
      ? "dark"
      : "light";
  }

  let shareBusy = $state(false);
  let shareLabel = $state("Share");
  let runShortcut = $state("Ctrl+Enter");
  let theme = $state<Theme>(getInitialTheme());
  const docsUrl = import.meta.env.VITE_DOCS_URL || "../";

  onMount(() => {
    const darkMq = window.matchMedia?.("(prefers-color-scheme: dark)");
    const onColorSchemeChange = (e: MediaQueryListEvent) => {
      let hasSaved = false;
      try {
        const saved = window.localStorage.getItem(THEME_STORAGE_KEY);
        hasSaved = saved === "light" || saved === "dark";
      } catch {
        // ignore
      }
      if (!hasSaved) {
        theme = e.matches ? "dark" : "light";
      }
    };
    darkMq?.addEventListener("change", onColorSchemeChange);
    const platform =
      (navigator as Navigator & { userAgentData?: { platform?: string } })
        .userAgentData?.platform ??
      navigator.platform ??
      "";
    if (/mac|iphone|ipad|ipod/i.test(platform)) {
      runShortcut = "⌘Enter";
    }

    function onKeyDown(event: KeyboardEvent) {
      if (
        event.key === "Enter" &&
        (event.ctrlKey || event.metaKey) &&
        !event.altKey &&
        !event.shiftKey
      ) {
        event.preventDefault();
        event.stopPropagation();
        void onRun();
      }
    }

    window.addEventListener("keydown", onKeyDown, true);

    void (async () => {
      const shared = await decodeShareHash(window.location.hash);
      if (shared != null) {
        source = shared;
      }
    })();

    return () => {
      darkMq?.removeEventListener("change", onColorSchemeChange);
      window.removeEventListener("keydown", onKeyDown, true);
    };
  });

  $effect(() => {
    document.documentElement.dataset.theme = theme;
  });

  function toggleTheme() {
    theme = theme === "dark" ? "light" : "dark";
    try {
      window.localStorage.setItem(THEME_STORAGE_KEY, theme);
    } catch {
      // ignore storage errors
    }
  }

  function applyOutput(next: OutputSnapshot) {
    stdoutLog = next.stdoutLog;
    compilerLog = next.compilerLog;
    runtimeLog = next.runtimeLog;
    compileStatus = next.compileStatus;
    runtimeStatus = next.runtimeStatus;
  }

  function currentOutput(): OutputSnapshot {
    return {
      stdoutLog,
      compilerLog,
      runtimeLog,
      compileStatus,
      runtimeStatus,
    };
  }

  const statusText = $derived(formatStatusText(compileStatus, runtimeStatus));

  const activeExampleId = $derived(
    PLAYGROUND_EXAMPLES.find((example) => example.source === source)?.id ?? "",
  );

  function selectExample(example: PlaygroundExample) {
    if (busy) return;
    source = example.source;
    applyOutput(EMPTY_OUTPUT);
  }

  async function onShare() {
    if (shareBusy) return;
    examplesOpen = false;
    shareBusy = true;
    shareLabel = "Sharing…";
    try {
      const result = await shareSourceLink(source);
      shareLabel = result.label;
    } catch {
      shareLabel = "Share failed";
    } finally {
      shareBusy = false;
      window.setTimeout(() => {
        if (!shareBusy) shareLabel = "Share";
      }, 2000);
    }
  }

  function onStop() {
    if (!busy) return;
    const stoppedPhase = phase;
    cancelCompile();
    cancelRun();
    busy = false;
    busyLabel = "Run";
    phase = "idle";
    outputOpen = true;
    applyOutput(outputFromCancel(stoppedPhase, currentOutput()));
  }

  async function onRun() {
    if (busy) return;
    examplesOpen = false;
    busy = true;
    busyLabel = "Compiling...";
    phase = "compile";
    outputOpen = true;
    applyOutput(COMPILING_OUTPUT);

    let compileSnap = COMPILING_OUTPUT;

    try {
      const result = await compileSource(source);
      if (!busy) return;

      console.log("[compile]", {
        ok: result.ok,
        exitCode: result.exitCode,
        ms: result.ms,
        stdout: result.stdout,
        stderr: result.stderr,
        wasmBytes: result.wasm?.byteLength ?? null,
      });

      if (!(result.ok && result.wasm)) {
        applyOutput(outputFromCompileFailure(result));
        return;
      }

      compileSnap = outputFromCompileOk(result);
      applyOutput(compileSnap);
      busyLabel = "Running...";
      phase = "run";

      const run = await runWasmAsync(result.wasm);
      if (!busy) return;

      console.log("[run]", {
        ok: run.ok,
        exitCode: run.exitCode,
        stdout: run.stdout,
        stderr: run.stderr,
      });

      applyOutput(outputAfterRun(compileSnap, run));
    } catch (err) {
      if (isAbort(err) || !busy) return;
      console.log("[compile/run error]", err);
      applyOutput(outputFromCaught(err, phase, currentOutput()));
    } finally {
      if (busy) {
        busy = false;
        busyLabel = "Run";
        phase = "idle";
      }
    }
  }
</script>

<main>
  <header>
    <div class="brand">Capy-Playground</div>
    <div class="actions">
      <button
        type="button"
        class="run"
        onclick={onRun}
        disabled={busy}
        title={`Run (${runShortcut})`}
        aria-keyshortcuts="Control+Enter Meta+Enter"
      >
        <span class="run-label">{busyLabel}</span>
        <span class="run-sizer" aria-hidden="true">Compiling...</span>
      </button>
      <button type="button" class="stop" onclick={onStop} disabled={!busy}>
        Stop
      </button>
      <button
        type="button"
        class="share"
        onclick={onShare}
        disabled={shareBusy}
        title="Copy a link with the current source in the URL hash"
      >
        {shareLabel}
      </button>
      <ExamplesMenu
        bind:open={examplesOpen}
        disabled={busy}
        activeId={activeExampleId}
        onSelect={selectExample}
      />
    </div>
    <div class="header-right">
      <button
        type="button"
        class="theme-toggle"
        onclick={toggleTheme}
        aria-pressed={theme === "dark"}
        title={theme === "dark" ? "Switch to light mode" : "Switch to dark mode"}
      >
        {theme === "dark" ? "Light" : "Dark"}
      </button>
      <a class="docs-link" href={docsUrl} title="Open Capylang documentation">
        Docs
      </a>
    </div>
  </header>

  <Workspace
    bind:source
    {outputOpen}
    dark={theme === "dark"}
    status={statusText}
    stdout={stdoutLog}
    compiler={compilerLog}
    runtime={runtimeLog}
    onOpen={() => (outputOpen = true)}
    onClose={() => (outputOpen = false)}
  />
</main>

<style>
  :global(html, body, #app) {
    height: 100%;
    margin: 0;
  }

  main {
    box-sizing: border-box;
    height: 100%;
    display: flex;
    flex-direction: column;
    font-family: system-ui, sans-serif;
    color: var(--text);
    background: var(--bg);
    overflow: hidden;
  }

  header {
    flex: 0 0 auto;
    display: flex;
    align-items: center;
    gap: 0.75rem;
    min-height: 2.75rem;
    padding: 0.4rem 0.85rem;
    border-bottom: 1px solid var(--border);
    background: var(--surface);
    overflow-x: auto;
    scrollbar-width: thin;
  }

  .brand {
    font-size: 1rem;
    font-weight: 700;
    letter-spacing: 0.02em;
    white-space: nowrap;
    flex-shrink: 0;
  }

  @media (max-width: 640px) {
    .brand {
      display: none;
    }
  }

  .header-right {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    flex-shrink: 0;
  }

  .theme-toggle,
  .docs-link {
    flex-shrink: 0;
    font-size: 0.85rem;
    padding: 0.2rem 0.55rem;
    border: 1px solid var(--border);
    border-radius: 4px;
    background: var(--surface-subtle);
    color: var(--text);
    text-decoration: none;
  }

  .theme-toggle:hover:not(:disabled),
  .docs-link:hover {
    background: var(--surface-hover);
    border-color: var(--border-hover);
  }

  .actions {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    flex: 1 0 auto;
  }

  button {
    font: inherit;
    padding: 0.35rem 0.85rem;
    border: 1px solid var(--btn-primary-border);
    border-radius: 4px;
    background: var(--btn-primary-bg);
    color: var(--btn-primary-text);
    cursor: pointer;
    white-space: nowrap;
    flex-shrink: 0;
  }

  button:hover:not(:disabled) {
    background: var(--btn-primary-hover);
  }

  button:disabled {
    opacity: 0.6;
    cursor: not-allowed;
  }

  button.run {
    font-weight: 600;
    display: inline-grid;
    place-items: center;
  }

  .run-label,
  .run-sizer {
    grid-area: 1 / 1;
    white-space: nowrap;
  }

  .run-sizer {
    visibility: hidden;
    pointer-events: none;
  }

  button.stop,
  button.share {
    background: var(--btn-bg);
    color: var(--btn-text);
    border-color: var(--border-strong);
  }

  button.stop:hover:not(:disabled),
  button.share:hover:not(:disabled) {
    background: var(--btn-hover);
  }
</style>
