// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
import test from "node:test";
import assert from "node:assert/strict";
import { cleanCampaignUrl } from "../src/campaign.ts";

const base = "https://buuz.thetengis.com";

test("campaign and click ids go, the page stays", () => {
  assert.equal(cleanCampaignUrl(`${base}/?utm_source=fb&utm_medium=post&utm_campaign=launch`), `${base}/`);
  assert.equal(cleanCampaignUrl(`${base}/en/?fbclid=IwAR0abc`), `${base}/en/`);
  assert.equal(cleanCampaignUrl(`${base}/?gclid=x&msclkid=y&igshid=z&ttclid=t`), `${base}/`);
});

test("the direction and the other app parameters stay", () => {
  assert.equal(cleanCampaignUrl(`${base}/?utm_source=messenger&to=latin`), `${base}/?to=latin`);
  assert.equal(cleanCampaignUrl(`${base}/?to=latin&fbclid=a&lang=en`), `${base}/?to=latin&lang=en`);
  assert.equal(cleanCampaignUrl(`${base}/?utm_source=fb#help`), `${base}/#help`);
});

test("a clean URL needs no change", () => {
  assert.equal(cleanCampaignUrl(`${base}/`), null);
  assert.equal(cleanCampaignUrl(`${base}/?to=latin`), null);
  assert.equal(cleanCampaignUrl("not a url"), null);
});

import { SHORT_LINKS, pageOf } from "../src/shortlinks.ts";
import { langOfPath } from "../src/i18n.ts";

test("a short link becomes its page, the query stays", () => {
  assert.equal(cleanCampaignUrl(`${base}/fb`), `${base}/`);
  assert.equal(cleanCampaignUrl(`${base}/m?to=latin`), `${base}/?to=latin`);
  assert.equal(cleanCampaignUrl(`${base}/hn?utm_source=hn`), `${base}/en/`);
  assert.equal(cleanCampaignUrl(`${base}/fb/`), `${base}/`);
});

test("a short link has the language of its page", () => {
  assert.equal(langOfPath(pageOf("/fb")), "mn");
  assert.equal(langOfPath(pageOf("/hn")), "en");
  assert.equal(pageOf("/en/"), "/en/");
  assert.equal(pageOf("/privacy"), "/privacy");
});

test("each short link has a Vercel rewrite to the page's HTML", async () => {
  const { readFile } = await import("node:fs/promises");
  const vercel = JSON.parse(await readFile(new URL("../vercel.json", import.meta.url), "utf8"));
  for (const [short, page] of Object.entries(SHORT_LINKS)) {
    for (const source of [short, `${short}/`]) {
      const r = vercel.rewrites.find((x) => x.source === source);
      assert.ok(r, `no rewrite for ${source}`);
      assert.equal(r.destination, `${page}index.html`);
    }
  }
});
