// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { DRAFT_KEY, MAX_DRAFT, loadDraft, saveDraft } from "../src/draft.ts";

function memory() {
  const m = new Map();
  return { getItem: (k) => (m.has(k) ? m.get(k) : null), setItem: (k, v) => m.set(k, String(v)), removeItem: (k) => m.delete(k), m };
}

test("a saved draft comes back", () => {
  const s = memory();
  saveDraft(s, "sain baina uu");
  assert.equal(s.m.get(DRAFT_KEY), "sain baina uu");
  assert.equal(loadDraft(s), "sain baina uu");
});

test("an empty box deletes the draft", () => {
  const s = memory();
  saveDraft(s, "za");
  saveDraft(s, "");
  assert.equal(s.m.has(DRAFT_KEY), false);
  assert.equal(loadDraft(s), "");
});

test("no storage, a full storage or a refused storage is not an error", () => {
  assert.equal(loadDraft(null), "");
  assert.doesNotThrow(() => saveDraft(null, "za"));
  const full = { getItem: () => { throw new Error("denied"); }, setItem: () => { throw new DOMException("full", "QuotaExceededError"); }, removeItem: () => {} };
  assert.doesNotThrow(() => saveDraft(full, "za"));
  assert.equal(loadDraft(full), "");
});

test("a very long text is not kept", () => {
  const s = memory();
  saveDraft(s, "za");
  saveDraft(s, "a".repeat(MAX_DRAFT + 1));
  assert.equal(loadDraft(s), "");
});
