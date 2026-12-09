import { REPO, faq, missing, steps } from '../data';
import { Arrow } from '../icons';
import { Section, SectionHead } from '../ui';

export function Start() {
  return (
    <Section id="start">
      <SectionHead
        index="06"
        label="Getting started"
        title="Three steps. You bring the game you own."
        lead="Falcon ships no Minecraft files. The launcher signs you in, verifies the account and fetches what the client needs, then starts it."
      />

      <div className="steps" data-reveal>
        {steps.map((s) => (
          <article className="step" key={s.n}>
            <span className="step-num">{s.n}</span>
            <h3>{s.title}</h3>
            <p>{s.text}</p>
          </article>
        ))}
      </div>

      <div className="start-facts" data-reveal>
        <p>
          <span className="fact-label">Runs on</span>
          Windows 10 &amp; 11, Linux with glibc 2.35 or newer, macOS on Intel or Apple Silicon through Rosetta.
        </p>
        <p>
          <span className="fact-label">Needs</span>
          A Microsoft account that owns Minecraft: Java Edition, and a copy of the game’s files the launcher can download.
        </p>
        <p>
          <span className="fact-label">Never</span>
          Java, a JVM, an account of its own, or any Minecraft file inside this repository.
        </p>
      </div>
    </Section>
  );
}

export function Status() {
  return (
    <Section id="status" alt>
      <div className="status" data-reveal>
        <div className="status-copy">
          <p className="sec-label">
            <span className="sec-index">07</span>
            <span>Status</span>
          </p>
          <h2>Not finished.</h2>
          <p className="sec-lead">Falcon is usable, but it is not the whole game yet. This is what is missing, so that nobody is surprised.</p>
          <p className="status-link">
            <a className="text-link" href={`${REPO}#readme`} target="_blank" rel="noreferrer">
              The complete list is in the README
              <Arrow />
            </a>
          </p>
        </div>

        <div className="status-right">
          <ul className="status-list">
            {missing.map((m) => (
              <li key={m}>
                <span className="status-dash" aria-hidden="true" />
                {m}
              </li>
            ))}
          </ul>
          <p className="status-note">
            Shader packs are the one part of this release that is explicitly <strong>not 100% done</strong>: they render much further than before, but expect a preview, not a
            finished engine.
          </p>
        </div>
      </div>
    </Section>
  );
}

export function Faq() {
  return (
    <Section id="faq">
      <SectionHead index="08" label="FAQ" title="Questions." lead="Short answers to the ones that come up. Anything longer is in the repository’s documentation." />

      <div className="faq-list" data-reveal>
        {faq.map((f) => (
          <details className="faq" key={f.q}>
            <summary>
              <span>{f.q}</span>
              <span className="faq-mark" aria-hidden="true" />
            </summary>
            <p>{f.a}</p>
          </details>
        ))}
      </div>
    </Section>
  );
}
