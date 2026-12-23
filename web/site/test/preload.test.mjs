// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { preloadTags } from "../scripts/preload.mjs";

const files = ["assets/main-a1.js", "assets/buuz_bg-b2.wasm", "assets/nunito-buuz-c3.woff2", "assets/nunito-latin-d4.woff2", "assets/mn-e5.txt"];

test("the converter page fetches the engine and the font early", () => {
  const tags = preloadTags(files);
  assert.deepEqual(tags.map((t) => t.attrs.href), ["/assets/buuz_bg-b2.wasm", "/assets/nunito-buuz-c3.woff2"]);
  assert.deepEqual(tags[0].attrs, { rel: "preload", href: "/assets/buuz_bg-b2.wasm", as: "fetch", type: "application/wasm", crossorigin: "anonymous" });
  assert.deepEqual(tags[1].attrs, { rel: "preload", href: "/assets/nunito-buuz-c3.woff2", as: "font", type: "font/woff2", crossorigin: "anonymous" });
});

test("the word list is not preloaded: it loads only when typing needs it", () => {
  assert.ok(!preloadTags(files).some((t) => t.attrs.href.endsWith(".txt")));
});

test("missing files give no tags", () => {
  assert.deepEqual(preloadTags([]), []);
});
