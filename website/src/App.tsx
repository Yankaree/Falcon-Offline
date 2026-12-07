import type { ReactNode } from 'react';
import {
  VERSION,
  REPO,
  RELEASE,
  LAUNCHER_SIZE,
  platforms,
  startup,
  memory,
  startupRatio,
  memoryRatio,
  caveats,
  shots,
  changelog,
  missing,
  faq,
} from './data';

// ---- small pieces --------------------------------------------------------------------------------------------------------------

function Bar({ label, value, decimals = 0, suffix, scale, falcon = false, note }: { label: string; value: number; decimals?: number; suffix: string; scale: number; falcon?: boolean; note?: string }) {
  const width = Math.max(2, Math.min(100, (value / scale) * 100));
  return (
    <div className="bar">
      <div className="bar-top">
        <span>{label}</span>
        <span className="bar-value">
          {value.toFixed(decimals)}
          {suffix}
        </span>
      </div>
      <div className="bar-track" role="img" aria-label={`${label}: ${value.toFixed(decimals)}${suffix}`}>
        <span className={falcon ? 'bar-fill falcon' : 'bar-fill'} style={{ width: `${width}%` }} />
      </div>
      {note ? <p className="bar-note">{note}</p> : null}
    </div>
  );
}

function Eyebrow({ children }: { children: ReactNode }) {
  return <p className="eyebrow">{children}</p>;
}

function Arrow() {
  return (
    <svg width="14" height="14" viewBox="0 0 14 14" aria-hidden="true" focusable="false">
      <path d="M2 7h9M7.5 3.5 11 7l-3.5 3.5" fill="none" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round" />
    </svg>
  );
}

// ---- navigation ---------------------------------------------------------------------------------------------------------------

function Nav() {
  return (
    <header className="nav">
      <div className="container nav-inner">
        <a className="brand" href="#top" aria-label="Falcon, home">
          <img src="/falcon.png" alt="" width="26" height="26" />
          <span>Falcon</span>
        </a>
        <nav className="nav-links" aria-label="Main">
          <a href="#client">Client</a>
          <a href="#performance">Performance</a>
          <a href="#screenshots">Screenshots</a>
          <a href="#changelog">Changelog</a>
          <a href="#faq">FAQ</a>
        </nav>
        <div className="nav-actions">
          <a className="btn btn-quiet" href={REPO} target="_blank" rel="noreferrer">
            GitHub
          </a>
          <a className="btn btn-primary" href={RELEASE} target="_blank" rel="noreferrer">
            Download
          </a>
        </div>
      </div>
    </header>
  );
}

// ---- hero -----------------------------------------------------------------------------------------------------------------------

function Hero() {
  return (
    <section className="hero" id="top">
      <div className="hero-media" aria-hidden="true">
        <img src="/world.jpg" alt="" />
        <span className="hero-shade" />
        <span className="hero-fade" />
      </div>
      {/* The mark again, large and faint, on the far side of the hero: it reads as the project's own watermark over its own screenshot. */}
      <img className="hero-mark" src="/falcon.png" alt="" aria-hidden="true" draggable={false} />
      <div className="container hero-content">
        <span className="hero-badge">
          <img src="/falcon.png" alt="" width="40" height="40" draggable={false} />
          <span>Falcon</span>
        </span>
        <a className="release-pill" href="#changelog">
          <span className="dot" />
          v{VERSION} is out
          <span className="pill-sep">·</span>
          shader packs are in progress
          <Arrow />
        </a>
        <p className="eyebrow hero-eyebrow">Minecraft: Java Edition 26.3 &middot; Written in C++</p>
        <h1>
          The game you know.
          <br />
          Rebuilt in C++.
        </h1>
        <p className="hero-lead">
          A native Minecraft: Java Edition client and its own launcher. No Java, the game’s own menus, and a world that is ready in seconds. It reads your copy of the
          game, and it is open source.
        </p>
        <div className="hero-actions">
          <a className="btn btn-primary btn-lg" href={RELEASE} target="_blank" rel="noreferrer">
            Download the launcher
          </a>
          <a className="btn btn-ghost btn-lg" href={REPO} target="_blank" rel="noreferrer">
            View source
          </a>
        </div>
        <div className="hero-meta">
          <span>{platforms.join(' · ')}</span>
          <span className="sep" />
          <span>v{VERSION}</span>
          <span className="sep" />
          <span>Needs a Microsoft account that owns Java Edition</span>
        </div>
      </div>
      <div className="hero-caption">
        <span>Rendered by Falcon</span>
        <span>Singleplayer · 26.3</span>
      </div>
    </section>
  );
}

function StatStrip() {
  return (
    <section className="stat-strip" aria-label="Measured performance">
      <div className="container stats">
        <div className="stat">
          <div className="stat-num">
            {startup.falconLater.seconds.toFixed(1)}
            <span>s</span>
          </div>
          <p>from launch to standing in a new world</p>
        </div>
        <div className="stat">
          <div className="stat-num">
            {memory.falcon.mb}
            <span>MB</span>
          </div>
          <p>working set once the world is ready</p>
        </div>
        <div className="stat">
          <div className="stat-num">
            {memoryRatio.toFixed(1)}
            <span>×</span>
          </div>
          <p>less memory than the Java client in the same test</p>
        </div>
      </div>
      <p className="container stat-source">Same world, same seed, render distance 8, one PC. The method and its limits are under Performance.</p>
    </section>
  );
}

// ---- the client -----------------------------------------------------------------------------------------------------------------

function Client() {
  const points = [
    {
      title: 'Menus that are the menus',
      text: 'Every screen is laid out from the game’s own pictures, sizes and rules: title, world list, options, resource packs, pause, inventory. It looks like the game because it uses the same files.',
    },
    {
      title: 'The same world, from the seed',
      text: 'Terrain is a port of the game’s world generator, checked against the real game until the blocks match. Caves, ores, the Nether and the End are there; decoration is Falcon’s own approximation.',
    },
    {
      title: 'Nothing borrowed',
      text: 'Falcon contains no textures, sounds, data or code from Minecraft. The launcher reads the copy of the game you own and downloads the rest from Mojang, for your account.',
    },
  ];
  return (
    <section className="section" id="client">
      <div className="container">
        <Eyebrow>The client</Eyebrow>
        <div className="section-head">
          <h2>A client, not an emulator.</h2>
          <p className="section-lead">
            Falcon reimplements Minecraft: Java Edition’s client in C++20, one subsystem at a time, and holds it against the real game. Your copy of the game supplies the
            pictures and sounds; the program that draws them is Falcon’s.
          </p>
        </div>
        <div className="split">
          <figure className="shot-frame">
            <img src="/title.jpg" alt="Falcon’s title screen" width="1280" height="720" loading="lazy" />
            <figcaption>The title screen, drawn from your own game files</figcaption>
          </figure>
          <div className="points">
            {points.map((p) => (
              <div className="point" key={p.title}>
                <h3>{p.title}</h3>
                <p>{p.text}</p>
              </div>
            ))}
          </div>
        </div>
      </div>
    </section>
  );
}

// ---- performance ----------------------------------------------------------------------------------------------------------------

function Performance() {
  return (
    <section className="section section-alt" id="performance">
      <div className="container">
        <Eyebrow>Performance</Eyebrow>
        <div className="section-head">
          <h2>
            About {startupRatio.toFixed(1)}× faster to a world. About {memoryRatio.toFixed(1)}× less memory.
          </h2>
          <p className="section-lead">
            Falcon and the vanilla Java client, 26.3, in the same world with the same seed at render distance 8 on one PC. These are start-up time and memory.{' '}
            <strong>Frame rate was not compared</strong>, and vanilla does more work than Falcon does; the notes below say how much that matters.
          </p>
        </div>
        <div className="perf">
          <div className="chart">
            <h3>From starting the program to being in the world</h3>
            <p className="chart-sub">Seconds, lower is better. A new world that has to be generated.</p>
            <Bar label="Vanilla 26.3" value={startup.vanilla.seconds} decimals={1} suffix=" s" scale={startup.scale} note={`Two runs: ${startup.vanilla.runs}.`} />
            <Bar label="Falcon, first start" value={startup.falconFirst.seconds} decimals={1} suffix=" s" scale={startup.scale} falcon note={`Three runs: ${startup.falconFirst.runs}.`} />
            <Bar label="Falcon, later starts" value={startup.falconLater.seconds} decimals={1} suffix=" s" scale={startup.scale} falcon note={`Two runs: ${startup.falconLater.runs}.`} />
          </div>
          <div className="chart">
            <h3>Memory 30 seconds after the world is ready</h3>
            <p className="chart-sub">Megabytes of working set (what Task Manager shows), lower is better.</p>
            <Bar label="Vanilla 26.3, render distance 8" value={memory.vanilla.mb} suffix=" MB" scale={memory.scale} note={`One run. Private memory ${memory.vanilla.privateMb} MB.`} />
            <Bar label="Falcon, render distance 8" value={memory.falcon.mb} suffix=" MB" scale={memory.scale} falcon note={`Three runs. Private memory ${memory.falcon.privateMb} MB.`} />
            <Bar
              label="Falcon, render distance 16"
              value={memory.falcon16.mb}
              suffix=" MB"
              scale={memory.scale}
              falcon
              note={`One run. Private memory ${memory.falcon16.privateMb} MB. Vanilla was not measured at 16.`}
            />
          </div>
        </div>
        <div className="perf-foot">
          <div className="big-stat">
            <span className="big-num">−33%</span>
            <span className="big-text">GPU time of the world pass at render distance 32, against Falcon’s own earlier renderer (CPU time −36%, same pictures).</span>
          </div>
          <div className="big-stat">
            <span className="big-num">{LAUNCHER_SIZE}</span>
            <span className="big-text">the Windows launcher, with the client inside it.</span>
          </div>
        </div>
        <details className="notes">
          <summary>How this was measured, and what it does not show</summary>
          <ul>
            {caveats.map((c) => (
              <li key={c.title}>
                <strong>{c.title}</strong> {c.text}
              </li>
            ))}
          </ul>
          <p>
            The scripts, raw numbers and method are in the repository: <a href={`${REPO}/blob/main/docs/vs-vanilla.md`}>docs/vs-vanilla.md</a> and{' '}
            <a href={`${REPO}/blob/main/docs/performance.md`}>docs/performance.md</a>.
          </p>
        </details>
      </div>
    </section>
  );
}

// ---- screenshots ----------------------------------------------------------------------------------------------------------------

function Screenshots() {
  return (
    <section className="section" id="screenshots">
      <div className="container">
        <Eyebrow>In game</Eyebrow>
        <div className="section-head">
          <h2>Every frame is Falcon.</h2>
          <p className="section-lead">Screenshots of the client itself. The menus and the world are drawn from the game’s files on the player’s PC.</p>
        </div>
        <div className="gallery">
          {shots.map((s, i) => (
            <figure className={i === 0 ? 'gallery-item wide' : 'gallery-item'} key={s.src}>
              <img src={s.src} alt={s.alt} width="1280" height="720" loading="lazy" />
              <figcaption>{s.caption}</figcaption>
            </figure>
          ))}
        </div>
      </div>
    </section>
  );
}

// ---- changelog ------------------------------------------------------------------------------------------------------------------

function Changelog() {
  return (
    <section className="section section-alt" id="changelog">
      <div className="container">
        <Eyebrow>Releases</Eyebrow>
        <div className="section-head">
          <h2>What changed in {changelog[0].version}.</h2>
          <p className="section-lead">Falcon is built in the open. Every release is a list of real changes, not a version number.</p>
        </div>
        {changelog.map((release) => (
          <article className="release" key={release.version}>
            <div className="release-head">
              <div>
                <h3>
                  Falcon {release.version}
                  <span className="release-badge">Latest</span>
                </h3>
                <p className="release-date">{release.date}</p>
              </div>
              <a className="text-link" href={RELEASE} target="_blank" rel="noreferrer">
                Read the release <Arrow />
              </a>
            </div>
            <p className="release-summary">{release.summary}</p>
            <ul className="release-list">
              {release.items.map((item) => (
                <li key={item}>{item}</li>
              ))}
            </ul>
          </article>
        ))}
        <p className="release-foot">
          <a href={`${REPO}/releases`} target="_blank" rel="noreferrer">
            All releases on GitHub
          </a>
        </p>
      </div>
    </section>
  );
}

// ---- how it works --------------------------------------------------------------------------------------------------------------

function How() {
  const steps = [
    { n: '01', title: 'Sign in', text: 'The launcher opens Microsoft’s own sign-in page. Your password never goes through Falcon. It then checks with Mojang that the account owns Java Edition.' },
    { n: '02', title: 'Download', text: 'On the first Play it downloads the game’s pictures, sounds and languages from Mojang for your account, and Falcon’s data tables from this project’s release.' },
    { n: '03', title: 'Play', text: 'It starts the client, which checks with Mojang again that the account owns the game before it opens. The world is made by Falcon’s own generator.' },
  ];
  return (
    <section className="section" id="how">
      <div className="container">
        <Eyebrow>Getting started</Eyebrow>
        <div className="section-head">
          <h2>Three steps.</h2>
          <p className="section-lead">You bring the game you already own. The launcher brings the rest.</p>
        </div>
        <div className="steps">
          {steps.map((s) => (
            <div className="step" key={s.n}>
              <span className="step-num">{s.n}</span>
              <h3>{s.title}</h3>
              <p>{s.text}</p>
            </div>
          ))}
        </div>
      </div>
    </section>
  );
}

// ---- status --------------------------------------------------------------------------------------------------------------------

function Missing() {
  return (
    <section className="section section-alt" id="status">
      <div className="container">
        <div className="status-box">
          <div className="status-copy">
            <Eyebrow>Status</Eyebrow>
            <h2>Not finished.</h2>
            <p className="section-lead">Falcon is usable, but it is not the whole game yet. This is what is missing, so that nobody is surprised.</p>
            <p className="status-link">
              <a href={`${REPO}#readme`} target="_blank" rel="noreferrer">
                The complete list is in the README <Arrow />
              </a>
            </p>
          </div>
          <ul className="status-list">
            {missing.map((m) => (
              <li key={m}>{m}</li>
            ))}
          </ul>
        </div>
        <div className="status-note">
          Shader packs are the one part of this release that is explicitly <strong>not 100% done</strong>: they render much further than before, but expect a preview, not
          a finished engine.
        </div>
      </div>
    </section>
  );
}

// ---- faq ------------------------------------------------------------------------------------------------------------------------

function Faq() {
  return (
    <section className="section" id="faq">
      <div className="container faq-wrap">
        <Eyebrow>FAQ</Eyebrow>
        <div className="section-head">
          <h2>Questions.</h2>
        </div>
        <div className="faq-list">
          {faq.map((f) => (
            <details className="faq" key={f.q}>
              <summary>{f.q}</summary>
              <p>{f.a}</p>
            </details>
          ))}
        </div>
      </div>
    </section>
  );
}

// ---- footer ---------------------------------------------------------------------------------------------------------------------

function Footer() {
  return (
    <footer className="footer">
      <div className="container footer-grid">
        <div className="footer-brand">
          <a className="brand" href="#top">
            <img src="/falcon.png" alt="" width="24" height="24" />
            <span>Falcon</span>
          </a>
          <p>A Minecraft: Java Edition 26.3 client, rebuilt in C++ and open source.</p>
          <p className="footer-version">v{VERSION}</p>
        </div>
        <div className="footer-col">
          <h3>Project</h3>
          <a href={REPO} target="_blank" rel="noreferrer">
            Source
          </a>
          <a href={`${REPO}/releases`} target="_blank" rel="noreferrer">
            Releases
          </a>
          <a href={`${REPO}/blob/main/README.md`} target="_blank" rel="noreferrer">
            README
          </a>
          <a href={`${REPO}/blob/main/docs/performance.md`} target="_blank" rel="noreferrer">
            Benchmarks
          </a>
        </div>
        <div className="footer-col">
          <h3>Legal</h3>
          <a href={`${REPO}/blob/main/LICENSE`} target="_blank" rel="noreferrer">
            Apache 2.0
          </a>
          <span>Not affiliated with Mojang or Microsoft.</span>
          <span>Minecraft is a trademark of Mojang Synergies AB.</span>
        </div>
      </div>
      <div className="container footer-bottom">
        <span>Independent project, not approved by Mojang or Microsoft.</span>
        <span>Benchmarks measured on one PC; see the notes.</span>
      </div>
    </footer>
  );
}

export default function App() {
  return (
    <>
      <Nav />
      <main>
        <Hero />
        <StatStrip />
        <Client />
        <Performance />
        <Screenshots />
        <Changelog />
        <How />
        <Missing />
        <Faq />
      </main>
      <Footer />
    </>
  );
}
