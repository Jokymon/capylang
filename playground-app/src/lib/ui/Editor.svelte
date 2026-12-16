<script lang="ts">
  import { onMount, onDestroy } from "svelte";
  import { EditorView, basicSetup } from "codemirror";
  import { Compartment, EditorState } from "@codemirror/state";
  import { HighlightStyle, syntaxHighlighting } from "@codemirror/language";
  import { tags } from "@lezer/highlight";
  import { capylang } from "../editor/capylangLanguage";

  const darkEditorTheme = EditorView.theme(
    {
      "&": {
        backgroundColor: "#111114",
        color: "#e4e4e7",
      },
      ".cm-content": {
        caretColor: "#fafafa",
      },
      ".cm-cursor, .cm-dropCursor": {
        borderLeftColor: "#fafafa",
      },
      "&.cm-focused .cm-selectionBackground, .cm-selectionBackground, .cm-content ::selection":
        {
          backgroundColor: "#2e3b52",
        },
      ".cm-activeLine": {
        backgroundColor: "#1a1a20",
      },
      ".cm-gutters": {
        backgroundColor: "#141418",
        color: "#71717a",
        borderRight: "1px solid #27272a",
      },
      ".cm-activeLineGutter": {
        backgroundColor: "#1c1c22",
        color: "#d4d4d8",
      },
      ".cm-matchingBracket, .cm-nonmatchingBracket": {
        backgroundColor: "#27272a",
        outline: "1px solid #52525b",
      },
    },
    { dark: true },
  );

  const darkHighlightStyle = HighlightStyle.define([
    { tag: tags.keyword, color: "#c084fc" },
    { tag: tags.typeName, color: "#38bdf8" },
    { tag: tags.string, color: "#86efac" },
    { tag: tags.number, color: "#fbbf24" },
    { tag: tags.comment, color: "#71717a", fontStyle: "italic" },
    { tag: tags.operator, color: "#93c5fd" },
    { tag: tags.meta, color: "#f472b6" },
    { tag: tags.punctuation, color: "#a1a1aa" },
    { tag: tags.variableName, color: "#e4e4e7" },
  ]);

  const themeCompartment = new Compartment();

  let {
    value = $bindable(""),
    dark = false,
    onChange = undefined,
  }: {
    value?: string;
    dark?: boolean;
    onChange?: (text: string) => void;
  } = $props();

  let host: HTMLDivElement | undefined = $state();
  let view: EditorView | undefined;

  onMount(() => {
    if (!host) {
      throw new Error("Editor host element missing");
    }
    const state = EditorState.create({
      doc: value,
      extensions: [
        basicSetup,
        capylang(),
        themeCompartment.of(
          dark ? [darkEditorTheme, syntaxHighlighting(darkHighlightStyle)] : [],
        ),
        EditorView.updateListener.of((update) => {
          if (update.docChanged) {
            const next = update.state.doc.toString();
            if (next !== value) {
              value = next;
              onChange?.(next);
            }
          }
        }),
      ],
    });
    view = new EditorView({ state, parent: host });
  });

  $effect(() => {
    const next = value;
    if (!view) return;
    if (next !== view.state.doc.toString()) {
      view.dispatch({
        changes: { from: 0, to: view.state.doc.length, insert: next },
      });
    }
  });

  $effect(() => {
    const isDark = dark;
    if (!view) return;
    view.dispatch({
      effects: themeCompartment.reconfigure(
        isDark ? [darkEditorTheme, syntaxHighlighting(darkHighlightStyle)] : [],
      ),
    });
  });

  onDestroy(() => {
    view?.destroy();
  });

  export function getValue() {
    return view ? view.state.doc.toString() : value;
  }

  export function setValue(text: string) {
    if (!view) {
      value = text;
      return;
    }
    view.dispatch({
      changes: { from: 0, to: view.state.doc.length, insert: text },
    });
  }
</script>

<div class="editor-host" bind:this={host}></div>

<style>
  .editor-host {
    height: 100%;
    min-height: 0;
    overflow: hidden;
    border: 1px solid var(--editor-border);
    background: var(--editor-bg);
  }

  .editor-host :global(.cm-editor) {
    height: 100%;
    font-size: 14px;
  }

  .editor-host :global(.cm-scroller) {
    overflow: auto;
    font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
  }
</style>
