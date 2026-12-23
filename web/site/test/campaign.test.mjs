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
