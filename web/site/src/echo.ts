// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// Screen readers say the Latin keys as they are typed, but not what Buuz made
// of them: the output box changes its value, and a value change is not
// announced. At each word end the page says the Cyrillic word (#162).

/**
 * The Cyrillic of the word that the character before `caret` ended: a space
 * or a line break right after a word. `null` when no word just ended. The
 * text up to the caret is converted with and without the word, so the result
 * is exactly what the box shows (abbreviations, the particle).
 */
export function committedWord(text: string, caret: number, convert: (text: string) => string): string | null {
  const before = text.slice(0, caret);
  const m = /\S+\s$/.exec(before);
  if (!m) return null;
  const start = m.index;
  const head = convert(before.slice(0, start));
  const all = convert(before);
  if (!all.startsWith(head)) return null;
  return all.slice(head.length).trim() || null;
}
