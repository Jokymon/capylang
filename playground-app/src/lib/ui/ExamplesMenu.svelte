<script lang="ts">
  import { PLAYGROUND_EXAMPLES, type PlaygroundExample } from "../examples";

  let {
    disabled = false,
    activeId = "",
    open = $bindable(false),
    onSelect,
  }: {
    disabled?: boolean;
    activeId?: string;
    open?: boolean;
    onSelect: (example: PlaygroundExample) => void;
  } = $props();

  let menuEl: HTMLDivElement | undefined = $state();
  let buttonEl: HTMLButtonElement | undefined = $state();
  let menuTop = $state(0);
  let menuLeft = $state(0);

  function updatePosition() {
    if (!buttonEl) return;
    const rect = buttonEl.getBoundingClientRect();
    menuTop = rect.bottom + 4;
    menuLeft = Math.max(8, Math.min(rect.left, window.innerWidth - 210));
  }

  $effect(() => {
    if (!open) return;
    updatePosition();
    function onPointerDown(event: PointerEvent) {
      if (menuEl && !menuEl.contains(event.target as Node)) {
        open = false;
      }
    }
    function onKeyDown(event: KeyboardEvent) {
      if (event.key === "Escape") {
        open = false;
      }
    }
    window.addEventListener("pointerdown", onPointerDown);
    window.addEventListener("keydown", onKeyDown);
    window.addEventListener("resize", updatePosition);
    window.addEventListener("scroll", updatePosition, true);
    return () => {
      window.removeEventListener("pointerdown", onPointerDown);
      window.removeEventListener("keydown", onKeyDown);
      window.removeEventListener("resize", updatePosition);
      window.removeEventListener("scroll", updatePosition, true);
    };
  });

  function toggle() {
    if (disabled) return;
    open = !open;
  }

  function select(example: PlaygroundExample) {
    if (disabled) return;
    open = false;
    onSelect(example);
  }
</script>

<div class="example-menu" bind:this={menuEl}>
  <button
    type="button"
    class="examples-btn"
    bind:this={buttonEl}
    aria-haspopup="menu"
    aria-expanded={open}
    onclick={toggle}
    disabled={disabled}
  >
    Examples <span class="caret" aria-hidden="true">▾</span>
  </button>
  {#if open}
    <div
      class="example-dropdown"
      role="menu"
      aria-label="Examples"
      style="top: {menuTop}px; left: {menuLeft}px;"
    >
      {#each PLAYGROUND_EXAMPLES as example (example.id)}
        <button
          type="button"
          class="example-item"
          class:active={activeId === example.id}
          role="menuitemradio"
          aria-checked={activeId === example.id}
          onclick={() => select(example)}
        >
          {example.label}
        </button>
      {/each}
    </div>
  {/if}
</div>

<style>
  .example-menu {
    position: relative;
  }

  button {
    font: inherit;
    padding: 0.35rem 0.85rem;
    border: 1px solid var(--border-strong);
    border-radius: 4px;
    background: var(--btn-bg);
    color: var(--btn-text);
    cursor: pointer;
  }

  button:hover:not(:disabled) {
    background: var(--btn-hover);
  }

  button:disabled {
    opacity: 0.6;
    cursor: not-allowed;
  }

  .examples-btn {
    display: inline-flex;
    align-items: center;
    gap: 0.35rem;
  }

  .caret {
    font-size: 0.75em;
    line-height: 1;
  }

  .example-dropdown {
    position: fixed;
    z-index: 50;
    min-width: 12.5rem;
    padding: 0.25rem;
    border: 1px solid var(--border);
    border-radius: 6px;
    background: var(--surface);
    box-shadow: var(--menu-shadow);
    display: flex;
    flex-direction: column;
    gap: 0.125rem;
  }

  button.example-item {
    width: 100%;
    text-align: left;
    padding: 0.4rem 0.65rem;
    border: none;
    border-radius: 4px;
    background: transparent;
    color: var(--text);
  }

  button.example-item:hover:not(:disabled) {
    background: var(--surface-subtle);
  }

  button.example-item.active {
    background: var(--surface-active);
    font-weight: 600;
  }
</style>
