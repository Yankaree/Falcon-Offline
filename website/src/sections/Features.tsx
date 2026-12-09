import { features } from '../data';
import { FeatureIcon } from '../icons';
import { Section, SectionHead } from '../ui';

export function Features() {
  return (
    <Section id="features" alt>
      <SectionHead
        index="02"
        label="In the client"
        title="What is already working."
        lead="Not a wrapper around the Java client: these are Falcon’s own subsystems, and where the game has a rule, Falcon follows it. The next section shows what is still missing."
      />

      <div className="feature-grid" data-reveal>
        {features.map((f, i) => (
          <article className="feature" key={f.title}>
            <div className="feature-top">
              <span className="feature-icon">
                <FeatureIcon name={f.icon} />
              </span>
              <span className="feature-index">{String(i + 1).padStart(2, '0')}</span>
            </div>
            <h3>
              {f.title}
              {f.flag ? <span className="flag">{f.flag}</span> : null}
            </h3>
            <p>{f.text}</p>
          </article>
        ))}
      </div>

      <p className="feature-foot" data-reveal>
        Villages, enchanting, brewing and the rest of redstone are not in yet. <a className="inline-link" href="#status">The status section says what that means.</a>
      </p>
    </Section>
  );
}
