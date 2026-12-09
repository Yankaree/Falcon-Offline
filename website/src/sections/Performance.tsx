import { REPO, caveats, downloads, memory, memoryRatio, startup, startupRatio } from '../data';
import { Bar, Section, SectionHead } from '../ui';

export function Performance() {
  return (
    <Section id="performance" alt>
      <SectionHead
        index="04"
        label="Performance"
        title={
          <>
            About {startupRatio.toFixed(1)}× faster to a world.
            <br />
            About {memoryRatio.toFixed(1)}× less memory.
          </>
        }
        lead={
          <>
            Falcon and the vanilla Java client, 26.3, in the same world with the same seed at render distance 8 on one PC. These are start-up time and memory.{' '}
            <strong>Frame rate was not compared</strong>, and vanilla does more work than Falcon does; the notes below say how much that matters.
          </>
        }
      />

      <div className="perf-grid">
        <div className="chart" data-reveal>
          <header className="chart-head">
            <h3>From starting the program to being in the world</h3>
            <p className="chart-spec mono">Seconds · lower is better</p>
          </header>
          <p className="chart-sub">A new world that has to be generated.</p>
          <Bar label="Vanilla 26.3" value={startup.vanilla.seconds} decimals={1} suffix=" s" scale={startup.scale} note={`Two runs: ${startup.vanilla.runs}.`} />
          <Bar label="Falcon, first start" value={startup.falconFirst.seconds} decimals={1} suffix=" s" scale={startup.scale} falcon note={`Three runs: ${startup.falconFirst.runs}.`} />
          <Bar label="Falcon, later starts" value={startup.falconLater.seconds} decimals={1} suffix=" s" scale={startup.scale} falcon note={`Two runs: ${startup.falconLater.runs}.`} />
        </div>

        <div className="chart" data-reveal>
          <header className="chart-head">
            <h3>Memory 30 seconds after the world is ready</h3>
            <p className="chart-spec mono">Megabytes · lower is better</p>
          </header>
          <p className="chart-sub">Working set, the number Task Manager shows.</p>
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

      <div className="perf-specs" data-reveal>
        <div className="spec">
          <span className="spec-num">−33%</span>
          <p>GPU time of the world pass at render distance 32, against Falcon’s own earlier renderer. CPU time −36%, the same pictures.</p>
        </div>
        <div className="spec">
          <span className="spec-num">{downloads[0].size}</span>
          <p>The Windows launcher, with the client inside it.</p>
        </div>
        <div className="spec">
          <span className="spec-num">2.4 MB</span>
          <p>The data tables the launcher downloads. They hold numbers, shapes and facts — no textures, sounds or code.</p>
        </div>
      </div>

      <details className="notes" data-reveal>
        <summary>
          How this was measured, and what it does not show
          <span className="summary-mark" aria-hidden="true" />
        </summary>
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
    </Section>
  );
}
