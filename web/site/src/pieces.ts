// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// The converter box converts its whole text on every key. With the word list
// on, each word costs time, so a long text made typing slow on phones (#156).
// Here the text is cut into pieces that convert on their own, and the result
// of each piece is kept: a key then converts only the piece it changed.
//
// A piece ends after a line break, or after `.` `!` `?` `,` `;` `:` and a
// space or a tab. The core forgets the previous word at these keys (the
// particle уу/үү only follows a word across plain spaces), and the space ends
// the run, so a piece converts the same alone as inside the whole text.
// test/pieces.test.mjs checks this on the benchmark corpus.

const PIECE = /[^\n]*?(?:[.!?,;:]+[ \t]+|\n)|[^\n]+/g;

/** Cut `text` into pieces that convert independently. They join back to `text`. */
export function splitPieces(text: string): string[] {
  return text.match(PIECE) ?? [];
}

/** Kept results of converted pieces, for one context (config, language, word list, user words). */
export class PieceCache {
  private kept = new Map<string, string>();
  private context = "";
  private readonly limit: number;

  constructor(limit = 2000) {
    this.limit = limit;
  }

  get size(): number {
    return this.kept.size;
  }

  /** Convert `text` piece by piece with `fn`. A new `context` forgets every kept result. */
  convert(text: string, context: string, fn: (piece: string) => string): string {
    if (context !== this.context) {
      this.kept.clear();
      this.context = context;
    }
    let out = "";
    for (const piece of splitPieces(text)) {
      let result = this.kept.get(piece);
      if (result === undefined) {
        result = fn(piece);
        if (this.kept.size >= this.limit) this.kept.clear();
        this.kept.set(piece, result);
      }
      out += result;
    }
    return out;
  }
}
