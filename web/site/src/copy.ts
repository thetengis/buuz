// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// Copy for every browser, also the Facebook and Messenger in-app browsers.
// Some of them have no `navigator.clipboard`, or refuse it. Then the old
// `execCommand("copy")` way runs. When both fail, the caller must not say
// "Copied".

export interface ClipboardLike {
  writeText?: (text: string) => Promise<void>;
}

/** Copy `text`. `legacy` is the old way and gives true when it copied. Never throws. */
export async function copyText(text: string, clipboard: ClipboardLike | undefined, legacy: () => boolean): Promise<boolean> {
  if (!text) return false;
  try {
    if (typeof clipboard?.writeText === "function") {
      await clipboard.writeText(text);
      return true;
    }
  } catch {
    /* refused: try the old way */
  }
  try {
    return legacy();
  } catch {
    return false;
  }
}
