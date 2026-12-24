// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// Short links, one for each launch channel. The free Vercel plan does not show
// UTM tags, but its Pages panel counts each path. vercel.json rewrites each
// short path to the page's HTML, so the canonical link stays the main page.
// After analytics has read the address, campaign.ts puts the page path back.

export const SHORT_LINKS: Record<string, string> = {
  "/fb": "/", // own Facebook posts
  "/g": "/", // Facebook groups
  "/m": "/", // Messenger to friends
  "/tt": "/", // TikTok, Instagram and Facebook Reels
  "/th": "/", // Threads and X
  "/p": "/", // press
  "/hn": "/en/", // Hacker News
  "/r": "/en/", // Reddit
};

/** The page path of `path`: the target of a short link, or `path` itself. */
export function pageOf(path: string): string {
  const bare = path.length > 1 && path.endsWith("/") ? path.slice(0, -1) : path;
  return SHORT_LINKS[bare] ?? path;
}
