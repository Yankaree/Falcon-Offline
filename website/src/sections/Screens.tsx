import { useState } from 'react';
import { shots } from '../data';
import { Section, SectionHead } from '../ui';

function Chevron({ back = false }: { back?: boolean }) {
  return (
    <svg width="18" height="18" viewBox="0 0 18 18" fill="none" aria-hidden="true" focusable="false" style={back ? { transform: 'rotate(180deg)' } : undefined}>
      <path d="M6 3.5 11.5 9 6 14.5" stroke="currentColor" strokeWidth="1.4" />
    </svg>
  );
}

export function Screens() {
  const [active, setActive] = useState(0);
  const count = shots.length;
  const go = (next: number) => setActive(((next % count) + count) % count);

  return (
    <Section id="screens">
      <SectionHead
        index="03"
        label="In game"
        title="Every frame is Falcon."
        lead="Screenshots of the client itself, with the menus and the world read from the game’s files on the player’s PC. No re-touching, no other game."
      />

      <div
        className="carousel"
        data-reveal
        role="group"
        aria-roledescription="carousel"
        aria-label="Screenshots of Falcon"
        tabIndex={0}
        onKeyDown={(e) => {
          if (e.key === 'ArrowRight') {
            e.preventDefault();
            go(active + 1);
          }
          if (e.key === 'ArrowLeft') {
            e.preventDefault();
            go(active - 1);
          }
        }}
      >
        <div className="carousel-stage">
          {shots.map((s, i) => (
            <figure className={i === active ? 'slide on' : 'slide'} key={s.src} aria-hidden={i !== active}>
              <img src={s.src} alt={s.alt} width="1920" height="803" loading={i === 0 ? 'eager' : 'lazy'} draggable={false} />
            </figure>
          ))}
          <div className="slide-shade" aria-hidden="true" />
          <div className="carousel-controls">
            <button type="button" onClick={() => go(active - 1)} aria-label="Previous screenshot">
              <Chevron back />
            </button>
            <button type="button" onClick={() => go(active + 1)} aria-label="Next screenshot">
              <Chevron />
            </button>
          </div>
          <span className="carousel-count">
            {String(active + 1).padStart(2, '0')}<span>/</span>{String(count).padStart(2, '0')}
          </span>
        </div>

        <div className="carousel-rail">
          <ol className="rail-list">
            {shots.map((s, i) => (
              <li key={s.src}>
                <button type="button" className={i === active ? 'rail-item on' : 'rail-item'} onClick={() => go(i)} aria-current={i === active}>
                  <span className="rail-num">{String(i + 1).padStart(2, '0')}</span>
                  <span className="rail-caption">{s.caption}</span>
                </button>
              </li>
            ))}
          </ol>
          <p className="carousel-note">
            Falcon’s own output, captured hidden. HUD hidden with <span className="mono">F1</span> for the two wide shots.
          </p>
        </div>
      </div>
    </Section>
  );
}
