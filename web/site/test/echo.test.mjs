// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import init, { convert_with_config, default_config_text } from "../src/wasm/buuz.js";
import { committedWord } from "../src/echo.ts";

await init({ module_or_path: await readFile(new URL("../src/wasm/buuz_bg.wasm", import.meta.url)) });
const cfg = default_config_text();
const conv = (s) => convert_with_config(s, cfg);
const at = (text) => committedWord(text, text.length, conv);

test("a space after a word gives the word in Cyrillic", () => {
  assert.equal(at("sain "), "сайн");
  assert.equal(at("sain baina "), "байна");
  assert.equal(at("geree. "), "гэрээ.");
  assert.equal(at("geree.\n"), "гэрээ.");
});

test("an abbreviation gives all it became", () => {
  assert.equal(at("yu bnu "), "байна уу");
});

test("the particle follows the word before it, as in the box", () => {
  assert.equal(at("irsen uu "), "үү");
});

test("no word was just ended: nothing to say", () => {
  assert.equal(at(""), null);
  assert.equal(at("sai"), null);
  assert.equal(at("geree."), null);
  assert.equal(at("sain  "), null);
  assert.equal(at("\n"), null);
});

test("the caret decides, not the end of the text", () => {
  const text = "sain baina uu";
  assert.equal(committedWord(text, 5, conv), "сайн");
});
