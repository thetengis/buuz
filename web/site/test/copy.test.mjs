// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { copyText } from "../src/copy.ts";

const never = () => assert.fail("the old way must not run");

test("the clipboard API copies", async () => {
  let got;
  assert.equal(await copyText("сайн", { writeText: async (t) => void (got = t) }, never), true);
  assert.equal(got, "сайн");
});

test("in-app browsers without the clipboard API use the old way", async () => {
  assert.equal(await copyText("сайн", undefined, () => true), true);
  assert.equal(await copyText("сайн", {}, () => true), true);
  const denied = { writeText: async () => { throw new DOMException("no", "NotAllowedError"); } };
  assert.equal(await copyText("сайн", denied, () => true), true);
});

test("a copy that fails in both ways says so", async () => {
  assert.equal(await copyText("сайн", undefined, () => false), false);
  assert.equal(await copyText("сайн", undefined, () => { throw new Error("x"); }), false);
  assert.equal(await copyText("", { writeText: async () => {} }, never), false);
});
