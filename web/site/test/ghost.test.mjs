// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import init, { convert } from "../src/wasm/buuz.js";
import { seasonalPhrases, withSeason } from "../src/ghost.ts";

await init({ module_or_path: await readFile(new URL("../src/wasm/buuz_bg.wasm", import.meta.url)) });

const day = (s) => new Date(`${s}T12:00:00`);

test("Tsagaan Sar greetings show from about two weeks before the day until a few days after", () => {
  assert.deepEqual(seasonalPhrases(day("2027-01-10")), []);
  assert.ok(seasonalPhrases(day("2027-01-24")).length > 0);
  assert.ok(seasonalPhrases(day("2027-02-07")).length > 0);
  assert.ok(seasonalPhrases(day("2027-02-11")).length > 0);
  assert.deepEqual(seasonalPhrases(day("2027-02-13")), []);
  assert.deepEqual(seasonalPhrases(day("2026-12-23")), []);
});

test("in the season a greeting comes first, the other phrases follow", () => {
  const pool = ["a", "b"];
  const out = withSeason(pool, day("2027-02-01"));
  assert.ok(seasonalPhrases(day("2027-02-01")).includes(out[0]));
  assert.deepEqual(out.slice(-2), pool);
  assert.deepEqual(withSeason(pool, day("2027-03-01")), pool);
});

test("each greeting converts to the right Cyrillic without the word list", () => {
  const want = {
    "amar baina uu": "амар байна уу",
    "saihan shinelj baina uu": "сайхан шинэлж байна уу",
    "sar shinedee saihan shineleerei": "сар шинэдээ сайхан шинэлээрэй",
    "tsagaan sariin mend": "цагаан сарын мэнд",
  };
  const list = seasonalPhrases(day("2027-02-01"));
  assert.deepEqual([...list].sort(), Object.keys(want).sort());
  for (const p of list) assert.equal(convert(p), want[p]);
});
