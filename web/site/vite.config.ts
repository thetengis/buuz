// SPDX-License-Identifier: MIT OR Apache-2.0
import { defineConfig } from "vite";
import { resolve } from "node:path";
import { preloadTags } from "./scripts/preload.mjs";

export default defineConfig({
  plugins: [
    {
      // The converter page fetches the engine and the font early (scripts/preload.mjs, #172).
      name: "buuz-preload",
      transformIndexHtml: {
        order: "post",
        handler(_html, ctx) {
          if (!ctx.bundle || !ctx.path.endsWith("/index.html")) return [];
          return preloadTags(Object.keys(ctx.bundle));
        },
      },
    },
  ],
  // The word list lives in ../../data/wordlist and is imported with ?url, so
  // the build emits it as its own hashed asset (not inside the JS bundle).
  server: { fs: { allow: [__dirname, resolve(__dirname, "../../data/wordlist")] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
    rollupOptions: {
      input: {
        main: resolve(__dirname, "index.html"),
        privacy: resolve(__dirname, "privacy.html"),
        cookies: resolve(__dirname, "cookies.html"),
        help: resolve(__dirname, "help.html"),
        notFound: resolve(__dirname, "404.html"),
      },
    },
  },
});
