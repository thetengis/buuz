// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
//
// Preload links for the converter page. The browser finds the engine (wasm)
// only after the main script runs, and the font only after the CSS. On a slow
// phone connection that cost about 0.7 s before the first conversion (#172).

/** Vite head tags that preload the engine and the font, from the built file names. */
export function preloadTags(fileNames) {
  const tags = [];
  const wasm = fileNames.find((f) => /^assets\/buuz_bg-[\w-]+\.wasm$/.test(f));
  if (wasm) tags.push({ tag: "link", attrs: { rel: "preload", href: `/${wasm}`, as: "fetch", type: "application/wasm", crossorigin: "anonymous" }, injectTo: "head" });
  const font = fileNames.find((f) => /^assets\/nunito-buuz-[\w-]+\.woff2$/.test(f));
  if (font) tags.push({ tag: "link", attrs: { rel: "preload", href: `/${font}`, as: "font", type: "font/woff2", crossorigin: "anonymous" }, injectTo: "head" });
  return tags;
}
