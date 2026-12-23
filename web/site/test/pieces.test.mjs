// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import init, {
  config_set_option,
  convert_scheme,
  convert_with_config,
  default_config_text,
  load_word_list,
  scheme_ids,
} from "../src/wasm/buuz.js";
import { PieceCache, splitPieces } from "../src/pieces.ts";

await init({ module_or_path: await readFile(new URL("../src/wasm/buuz_bg.wasm", import.meta.url)) });
load_word_list(await readFile(new URL("../../../data/wordlist/mn.txt", import.meta.url), "utf8"));

test("the pieces join back to the text", () => {
  for (const text of ["", "a", "sain\n", "\n\n", "za, ok. bn? bn!\tyuu; tiim: za", "a.b.c http://x.mn/a?b=c", "bn...  za\r\nok"]) {
    assert.equal(splitPieces(text).join(""), text);
  }
});

test("a piece ends after a line break, or after punctuation and a space", () => {
  assert.deepEqual(splitPieces("za, ok. bn\nyuu"), ["za, ", "ok. ", "bn\n", "yuu"]);
  assert.deepEqual(splitPieces("abc@x.mn ok"), ["abc@x.mn ok"]);
  assert.deepEqual(splitPieces("sain uu? uu"), ["sain uu? ", "uu"]);
});

// The cache is only correct if each piece converts the same alone as inside
// the whole text. Check it on real typing: the benchmark and the demo phrases.
async function corpus() {
  const lines = [];
  for (const f of ["habits.tsv", "manual.tsv"]) {
    const text = await readFile(new URL(`../../../data/benchmark/${f}`, import.meta.url), "utf8");
    for (const l of text.split("\n")) if (l && !l.startsWith("#")) lines.push(l.split("\t")[1]);
  }
  const phrases = JSON.parse(await readFile(new URL("../src/phrases.json", import.meta.url), "utf8")).map((p) => p[0]);
  const extra = [
    "bn uu? bi bn.", 'Sain uu! (hey) "za" -- \'ok\'', "id'ye 123 abc@x.mn http://a.b/c", "SAIN BAINA UU",
    "ii' aaviin. Unee!", "geree, uu", "ideh; uu bn", "ter: ve", "unee.\tee", "ok... ii'", "t.ye. za",
  ];
  return [...phrases, ...extra, ...lines.slice(0, 1500)];
}

test("each piece converts the same alone as in the whole text", async () => {
  const all = await corpus();
  let config = default_config_text();
  const configs = [config, config_set_option(config, "autocorrect", true), config_set_option(config, "smart_vowels", false)];
  for (const cfg of configs) {
    for (let i = 0; i < all.length; i++) {
      const text = all.slice(i, i + 6).join(["\n", " ", ", ", ". "][i % 4]);
      const whole = convert_with_config(text, cfg);
      const pieces = splitPieces(text).map((p) => convert_with_config(p, cfg)).join("");
      assert.equal(pieces, whole, JSON.stringify(text));
    }
  }
});

test("the same holds for every other typing language", async () => {
  const all = await corpus();
  for (const id of scheme_ids().split(",")) {
    for (let i = 0; i < 200; i++) {
      const text = all.slice(i, i + 6).join(["\n", " ", ", ", ". "][i % 4]);
      const pieces = splitPieces(text).map((p) => convert_scheme(id, p)).join("");
      assert.equal(pieces, convert_scheme(id, text), `${id}: ${JSON.stringify(text)}`);
    }
  }
});

test("the cache converts only the pieces it has not seen", () => {
  const seen = [];
  const fn = (p) => {
    seen.push(p);
    return p.toUpperCase();
  };
  const cache = new PieceCache();
  assert.equal(cache.convert("ab. cd. ef", "k", fn), "AB. CD. EF");
  assert.deepEqual(seen, ["ab. ", "cd. ", "ef"]);
  seen.length = 0;
  assert.equal(cache.convert("ab. cd. efg", "k", fn), "AB. CD. EFG");
  assert.deepEqual(seen, ["efg"]);
});

test("a new context empties the cache", () => {
  const seen = [];
  const cache = new PieceCache();
  cache.convert("ab. cd", "one", (p) => p);
  cache.convert("ab. cd", "two", (p) => (seen.push(p), p));
  assert.deepEqual(seen, ["ab. ", "cd"]);
});

test("the cache stays small", () => {
  const cache = new PieceCache(10);
  for (let i = 0; i < 100; i++) cache.convert(`w${i}`, "k", (p) => p);
  assert.ok(cache.size <= 10);
});
