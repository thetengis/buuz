// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// Phones: send the Cyrillic text straight to a chat app through the share
// sheet, instead of Copy, switch app, Paste (#167).

export interface ShareNavigator {
  share?: (data: { text: string }) => Promise<void>;
}

/** Show the share button only with a share sheet on a touch screen. */
export function canShareText(nav: ShareNavigator | undefined, coarsePointer: boolean): boolean {
  return coarsePointer && typeof nav?.share === "function";
}

/** Open the share sheet with `text`. A cancel is "cancelled"; any other problem is "failed". Never throws. */
export async function shareText(nav: ShareNavigator | undefined, text: string): Promise<"shared" | "cancelled" | "failed"> {
  if (!text || typeof nav?.share !== "function") return "failed";
  try {
    await nav.share({ text });
    return "shared";
  } catch (e) {
    return e instanceof DOMException && e.name === "AbortError" ? "cancelled" : "failed";
  }
}
