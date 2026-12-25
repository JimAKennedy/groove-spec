// SPDX-License-Identifier: Apache-2.0
import { defaultKeymap, history, historyKeymap } from "@codemirror/commands";
import { json } from "@codemirror/lang-json";
import { bracketMatching, syntaxHighlighting } from "@codemirror/language";
import { setDiagnostics } from "@codemirror/lint";
import { EditorState } from "@codemirror/state";
import { EditorView, drawSelection, keymap, lineNumbers } from "@codemirror/view";
import { classHighlighter } from "@lezer/highlight";

import { placeOf } from "./place.js";

/** An editor of a spec. Tab is left alone, so that it always moves on to what comes next. */
export class Editor {
  #view;
  #extensions;

  constructor(text, label, changed) {
    this.#extensions = [
      EditorState.lineSeparator.of("\n"), // so that a file comes back as it was
      lineNumbers(),
      history(),
      drawSelection(),
      bracketMatching(),
      json(),
      syntaxHighlighting(classHighlighter),
      keymap.of([...defaultKeymap, ...historyKeymap]),
      EditorView.contentAttributes.of({ "aria-label": label }),
      EditorView.updateListener.of((update) => update.docChanged && changed()),
    ];
    this.#view = new EditorView({ state: this.#stateOf(text) });
    this.element = this.#view.dom;
  }

  #stateOf(text) {
    return EditorState.create({ doc: text, extensions: this.#extensions });
  }

  get text() {
    return this.#view.state.sliceDoc();
  }
  set text(text) {
    this.#view.dispatch({ changes: { from: 0, to: this.#view.state.doc.length, insert: text } });
  }

  /** Forgets what was there before, so that undoing cannot bring it back. */
  open(text) {
    this.#view.setState(this.#stateOf(text));
  }

  /** Underlines what is refused, and nothing else. */
  mark(refusals) {
    const text = this.text;
    const marks = refusals.map(({ line, column, reason }) => ({
      ...placeOf(text, line, column),
      severity: "error",
      message: reason,
    }));
    this.#view.dispatch(setDiagnostics(this.#view.state, marks));
  }

  goTo({ line, column }) {
    const { from } = placeOf(this.text, line, column);
    this.#view.dispatch({ selection: { anchor: from }, scrollIntoView: true });
    this.#view.focus();
  }
}
