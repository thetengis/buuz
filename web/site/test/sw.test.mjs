// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";

// public/sw.js is a plain script. Run it without a worker to reach its functions.
const ctx = vm.createContext({ URL, Date });
vm.runInContext(await readFile(new URL("../public/sw.js", import.meta.url), "utf8"), ctx);
const { route, pageKey, stale } = ctx;
const O = "https://buuz.thetengis.com";

test("pages, assets and root files are served; nothing else is touched", () => {
  assert.equal(route(`${O}/`, "navigate", O), "page");
  assert.equal(route(`${O}/en/`, "navigate", O), "page");
  assert.equal(route(`${O}/assets/main-abc.js`, "cors", O), "asset");
  assert.equal(route(`${O}/assets/mn-abc.txt`, "cors", O), "asset");
  assert.equal(route(`${O}/buuz.svg`, "no-cors", O), "static");
  assert.equal(route(`${O}/api/feedback`, "cors", O), null);
  assert.equal(route(`${O}/api/feedback`, "navigate", O), null);
  assert.equal(route(`${O}/_vercel/insights/script.js`, "no-cors", O), null);
  assert.equal(route("https://github.com/thetengis/buuz", "navigate", O), null);
  assert.equal(route(`${O}/robots.txt`, "no-cors", O), null);
});

test("a page is cached once, whatever its query", () => {
  assert.equal(pageKey(`${O}/?lang=en#x`), `${O}/`);
  assert.equal(pageKey(`${O}/help`), `${O}/help`);
});

test("only old assets that the page does not use are deleted", () => {
  const now = Date.parse("2026-12-23T00:00:00Z");
  const old = "Mon, 01 Nov 2026 00:00:00 GMT";
  const fresh = "Mon, 21 Dec 2026 00:00:00 GMT";
  assert.equal(stale(old, false, now), true);
  assert.equal(stale(old, true, now), false);
  assert.equal(stale(fresh, false, now), false);
  assert.equal(stale(null, false, now), false);
});
