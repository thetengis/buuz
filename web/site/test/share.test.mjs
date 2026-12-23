// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { canShareText, shareText } from "../src/share.ts";

const nav = (share) => ({ share });

test("the button shows only with a share sheet and a touch screen", () => {
  assert.equal(canShareText(nav(async () => {}), true), true);
  assert.equal(canShareText(nav(async () => {}), false), false);
  assert.equal(canShareText(nav(undefined), true), false);
  assert.equal(canShareText(undefined, true), false);
});

test("the Cyrillic text goes to the share sheet", async () => {
  let got;
  assert.equal(await shareText(nav(async (d) => void (got = d)), "сайн уу"), "shared");
  assert.deepEqual(got, { text: "сайн уу" });
});

test("a cancelled share is not an error, other failures are", async () => {
  const abort = nav(async () => { throw new DOMException("no", "AbortError"); });
  assert.equal(await shareText(abort, "за"), "cancelled");
  const denied = nav(async () => { throw new DOMException("no", "NotAllowedError"); });
  assert.equal(await shareText(denied, "за"), "failed");
  assert.equal(await shareText(nav(undefined), "за"), "failed");
});

test("nothing to share", async () => {
  let called = false;
  assert.equal(await shareText(nav(async () => void (called = true)), ""), "failed");
  assert.equal(called, false);
});
