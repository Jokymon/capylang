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
  let shareBusy = $state(false);
  let shareLabel = $state("Share");
  let runShortcut = $state("Ctrl+Enter");
  const docsUrl = import.meta.env.VITE_DOCS_URL || "../";

  onMount(() => {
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
      window.removeEventListener("keydown", onKeyDown, true);
    };
  });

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
      {#if !outputOpen}
        <button type="button" class="show-output" onclick={() => (outputOpen = true)}>
          Show Output
        </button>
      {/if}
    </div>
    <a class="docs-link" href={docsUrl} title="Open Capylang documentation">
      Docs
    </a>
  </header>

  <Workspace
    bind:source
    {outputOpen}
    status={statusText}
    stdout={stdoutLog}
    compiler={compilerLog}
    runtime={runtimeLog}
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
    color: #1a1a1a;
    background: #f4f4f5;
    overflow: hidden;
  }

  header {
    flex: 0 0 auto;
    display: flex;
    align-items: center;
    gap: 1rem;
    min-height: 2.75rem;
    padding: 0.4rem 0.85rem;
    border-bottom: 1px solid #d4d4d8;
    background: #fff;
  }

  .brand {
    font-size: 1rem;
    font-weight: 700;
    letter-spacing: 0.02em;
  }

  .docs-link {
    flex-shrink: 0;
    font-size: 0.85rem;
    padding: 0.2rem 0.55rem;
    border: 1px solid #d4d4d8;
    border-radius: 4px;
    background: #f4f4f5;
    color: #27272a;
    text-decoration: none;
  }

  .docs-link:hover {
    background: #e4e4e7;
    border-color: #a1a1aa;
  }

  .actions {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    min-width: 0;
    flex: 1;
  }

  button {
    font: inherit;
    padding: 0.35rem 0.85rem;
    border: 1px solid #333;
    border-radius: 4px;
    background: #222;
    color: #fff;
    cursor: pointer;
  }

  button:hover:not(:disabled) {
    background: #444;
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
  button.share,
  button.show-output {
    background: #fff;
    color: #222;
    border-color: #888;
  }

  button.stop:hover:not(:disabled),
  button.share:hover:not(:disabled),
  button.show-output:hover:not(:disabled) {
    background: #eee;
  }

  .show-output {
    margin-left: auto;
  }
</style>
