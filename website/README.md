# Falcon's site

A small Vite + React + TypeScript page, hosted on Vercel at https://falcon.literaluu.xyz.

```
npm install
npm run dev        # http://localhost:5173
npm run build      # type-checks, then writes dist/
vercel deploy --prod --scope pygaps-devs-projects
```

## The page

- `src/data.ts`: every number and sentence the page states (the benchmark figures, the caveats, the download files, the FAQ). The figures are those of
  `docs/vs-vanilla.md`, `docs/benchmarks/vs-vanilla.json` and `docs/performance.md`; change them together, and say what was and was not measured. There is no
  frame-rate comparison with vanilla, and the page says so. The download names and sizes are those of the latest GitHub release (`releases/latest/download/...`),
  so a new release means checking them here.
- `src/App.tsx`: navigation, the measured strip, the page order, the footer and the reveal-on-scroll observer.
- `src/Hero.tsx`: the layered hero — the valley screenshot with pointer parallax, the game window over it, and the canvas of square flakes (off for
  `prefers-reduced-motion`).
- `src/sections/`: one file per block. `ui.tsx` and `icons.tsx` hold the shared pieces (section heads, buttons, bars, line icons).
- `src/styles.css`: all of the styling. The palette is the launcher's: night black (`#08090b`), frost white (`#ededed`), the red of the mark (`#f0392f`),
  and gold only on annotations (section numbers, the `PREVIEW` flag, the `Latest` badge). Square corners, no shadows, no glass. Type is Geist and Geist Mono,
  loaded from `@fontsource-variable`; there are no animation libraries.
- `public/`: the Falcon icon and four screenshots of Falcon itself.
- `vercel.json`: build settings and headers. In the Vercel project the root directory is `website`.
