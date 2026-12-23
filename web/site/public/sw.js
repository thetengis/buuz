// SPDX-License-Identifier: MIT OR Apache-2.0
// Copyright 2026 the Buuz contributors
//
// Offline support (#169). After one visit the converter works without a
// network: in the countryside, on a plane, on a bad mobile connection.
//
// - Pages: network first, so a new deploy shows at once. The cached copy is
//   used when the network fails or takes longer than 3 seconds.
// - /assets/*: the file names carry a hash and never change, so cache first.
// - A few root files (icons, manifest): cached copy at once, refreshed behind.
// - Everything else (the feedback API, analytics, other sites) is not touched.
//
// The page sends the list of files it loaded ("keep"), because the first visit
// loads them before this worker runs. The worker only stores the site's own
// files. It never sees what is typed: conversion has no network requests.
//
// To switch offline support off for everyone, replace this file with one that
// calls self.registration.unregister() and deletes the caches.

const PAGES = "buuz-pages-v1";
const ASSETS = "buuz-assets-v1";
const STATIC = /^\/(?:buuz\.svg|favicon\.svg|favicon-32\.png|apple-touch-icon\.png|icon-192\.png|icon-512\.png|site\.webmanifest)$/;
const MAX_AGE_DAYS = 30; // unused assets older than this are deleted

/** How a GET request is answered: "page", "asset", "static", or null (left to the network). */
function route(url, mode, origin) {
  const u = new URL(url);
  if (u.origin !== origin) return null;
  if (u.pathname.startsWith("/api/") || u.pathname.startsWith("/_vercel/")) return null;
  if (mode === "navigate") return "page";
  if (u.pathname.startsWith("/assets/")) return "asset";
  if (STATIC.test(u.pathname)) return "static";
  return null;
}

/** The cache key of a page: the path without query or hash, so /?lang=en and / share one copy. */
function pageKey(url) {
  const u = new URL(url);
  return u.origin + u.pathname;
}

/** Whether a cached asset can go: not in use now and older than MAX_AGE_DAYS by its Date header. */
function stale(dateHeader, inUse, now) {
  if (inUse) return false;
  const t = Date.parse(dateHeader || "");
  return !Number.isNaN(t) && now - t > MAX_AGE_DAYS * 86400000;
}

async function fromNetworkOrCache(request) {
  const cache = await caches.open(PAGES);
  const key = pageKey(request.url);
  const network = fetch(request).then(async (res) => {
    if (res.ok && res.type === "basic") await cache.put(key, res.clone());
    return res;
  });
  network.catch(() => {}); // a late failure after the cached copy was used
  const timeout = new Promise((resolve) => setTimeout(resolve, 3000));
  try {
    const first = await Promise.race([network, timeout]);
    if (first) return first;
    const cached = await cache.match(key);
    return cached || (await network);
  } catch {
    return (await cache.match(key)) || (await cache.match(new URL("/", request.url).href)) || Response.error();
  }
}

async function cacheFirst(request) {
  const cache = await caches.open(ASSETS);
  const hit = await cache.match(request);
  if (hit) return hit;
  const res = await fetch(request);
  if (res.ok && res.type === "basic") await cache.put(request, res.clone());
  return res;
}

async function cachedThenRefresh(request) {
  const cache = await caches.open(ASSETS);
  const hit = await cache.match(request);
  const refresh = fetch(request).then(async (res) => {
    if (res.ok && res.type === "basic") await cache.put(request, res.clone());
    return res;
  });
  if (hit) {
    refresh.catch(() => {});
    return hit;
  }
  return refresh;
}

/** Store the page and the files it loaded, and delete old unused assets. */
async function keep(page, urls, origin) {
  if (typeof page === "string" && route(page, "navigate", origin) === "page") {
    const pages = await caches.open(PAGES);
    if (!(await pages.match(pageKey(page)))) {
      try {
        const res = await fetch(pageKey(page));
        if (res.ok) await pages.put(pageKey(page), res);
      } catch {
        // Offline right now: the next visit tries again.
      }
    }
  }
  const cache = await caches.open(ASSETS);
  const wanted = new Set();
  for (const url of urls) {
    if (route(url, "no-cors", origin) === null) continue;
    wanted.add(url);
    if (!(await cache.match(url))) {
      try {
        const res = await fetch(url);
        if (res.ok) await cache.put(url, res);
      } catch {
        // Offline right now: the next visit tries again.
      }
    }
  }
  const now = Date.now();
  for (const req of await cache.keys()) {
    const res = await cache.match(req);
    if (res && stale(res.headers.get("date"), wanted.has(req.url), now)) await cache.delete(req);
  }
}

if (typeof self !== "undefined" && typeof self.addEventListener === "function") {
  self.addEventListener("install", (event) => {
    event.waitUntil(caches.open(PAGES).then((c) => c.add("/")).catch(() => {}));
    self.skipWaiting();
  });
  self.addEventListener("activate", (event) => {
    event.waitUntil(
      caches
        .keys()
        .then((keys) => Promise.all(keys.filter((k) => k.startsWith("buuz-") && k !== PAGES && k !== ASSETS).map((k) => caches.delete(k))))
        .then(() => self.clients.claim()),
    );
  });
  self.addEventListener("fetch", (event) => {
    const req = event.request;
    if (req.method !== "GET") return;
    const how = route(req.url, req.mode, self.location.origin);
    if (how === "page") event.respondWith(fromNetworkOrCache(req));
    else if (how === "asset") event.respondWith(cacheFirst(req));
    else if (how === "static") event.respondWith(cachedThenRefresh(req));
  });
  self.addEventListener("message", (event) => {
    const data = event.data;
    if (data && data.type === "keep" && Array.isArray(data.urls)) {
      event.waitUntil(keep(data.page, data.urls.filter((u) => typeof u === "string").slice(0, 200), self.location.origin));
    }
  });
}
