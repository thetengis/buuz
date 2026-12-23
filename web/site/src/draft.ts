// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// The Latin text survives a reload, a trip to Help and back, and a phone that
// discards the tab in the background (#158). It is kept in sessionStorage:
// one tab only, deleted by the browser when the tab closes, never sent.

import type { Store } from "./config";

export const DRAFT_KEY = "buuz.draft";
/** Longer text is not kept (sessionStorage is about 5 MB, shared with nothing else here). */
export const MAX_DRAFT = 200_000;

/** The tab's sessionStorage, or null where the browser refuses it. */
export function sessionStore(): Store | null {
  try {
    return sessionStorage;
  } catch {
    return null;
  }
}

/** The kept text, or "" when there is none or the storage refuses. */
export function loadDraft(store: Store | null): string {
  try {
    return store?.getItem(DRAFT_KEY) ?? "";
  } catch {
    return "";
  }
}

/** Keep `text`. An empty or very long text deletes the kept one. Never throws. */
export function saveDraft(store: Store | null, text: string): void {
  if (!store) return;
  try {
    if (text === "" || text.length > MAX_DRAFT) store.removeItem(DRAFT_KEY);
    else store.setItem(DRAFT_KEY, text);
  } catch {
    // Full or refused storage: the draft is a convenience, so give up quietly.
  }
}
