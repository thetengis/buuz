// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors

// Links from Facebook, Messenger and ads carry `utm_*` and click ids such as
// `fbclid`. Analytics reads them once on load. After that, take them out of the
// address bar, so a copied or shared link is the clean page URL. App
// parameters such as `?to=latin` stay.

const CLICK_IDS = new Set(["fbclid", "gclid", "gbraid", "wbraid", "msclkid", "igshid", "ttclid", "twclid", "yclid", "mc_cid", "mc_eid"]);

function isCampaign(name: string): boolean {
  return name.startsWith("utm_") || CLICK_IDS.has(name);
}

/** The URL without campaign parameters, or null when there is nothing to remove. */
export function cleanCampaignUrl(href: string): string | null {
  let url: URL;
  try {
    url = new URL(href);
  } catch {
    return null;
  }
  const names = [...url.searchParams.keys()].filter(isCampaign);
  if (names.length === 0) return null;
  for (const n of names) url.searchParams.delete(n);
  return url.href;
}

/** Remove campaign parameters from the address bar after analytics has read them. */
export function setupCampaignCleanup(): void {
  if (cleanCampaignUrl(location.href) === null) return;
  const run = (): void => {
    const clean = cleanCampaignUrl(location.href);
    if (clean) history.replaceState(history.state, "", clean);
  };
  const later = (): void => void setTimeout(run, 1500);
  if (document.readyState === "complete") later();
  else window.addEventListener("load", later, { once: true });
}
