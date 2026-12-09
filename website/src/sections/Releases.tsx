import { useState } from 'react';
import { RELEASE, REPO, changelog } from '../data';
import { Arrow } from '../icons';
import { Section, SectionHead } from '../ui';

export function Releases() {
  const [active, setActive] = useState(0);
  const release = changelog[active];

  return (
    <Section id="releases">
      <SectionHead
        index="05"
        label="Releases"
        title="Built in the open."
        lead="Every release is a list of real changes, not a version number. The three most recent are here; the full history is on GitHub."
      />

      <div className="releases" data-reveal>
        <div className="release-tabs" role="tablist" aria-label="Releases">
          {changelog.map((r, i) => (
            <button
              key={r.version}
              type="button"
              role="tab"
              aria-selected={i === active}
              className={i === active ? 'release-tab on' : 'release-tab'}
              onClick={() => setActive(i)}
            >
              <span className="tab-version">v{r.version}</span>
              <span className="tab-date">{r.date}</span>
              {i === 0 ? <span className="tab-latest">Latest</span> : null}
            </button>
          ))}
          <a className="release-all" href={`${REPO}/releases`} target="_blank" rel="noreferrer">
            All releases
            <Arrow />
          </a>
        </div>

        <article className="release-panel" role="tabpanel" aria-label={`Falcon ${release.version}`}>
          <header className="release-head">
            <div>
              <p className="release-kicker mono">
                {release.date}
                <span>·</span>
                {release.version === changelog[0].version ? 'Latest' : 'Release'}
              </p>
              <h3>Falcon {release.version}</h3>
            </div>
            <a className="text-link" href={RELEASE} target="_blank" rel="noreferrer">
              Release notes
              <Arrow />
            </a>
          </header>
          <p className="release-summary">{release.summary}</p>
          <ul className="release-items">
            {release.items.map((item) => (
              <li key={item}>{item}</li>
            ))}
          </ul>
        </article>
      </div>
    </Section>
  );
}
