import { Section, SectionHead } from '../ui';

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

export function Client() {
  return (
    <Section id="client">
      <SectionHead
        index="01"
        label="The client"
        title="A client, not an emulator."
        lead="Falcon reimplements Minecraft: Java Edition’s client in C++20, one subsystem at a time, and holds it against the real game. Your copy of the game supplies the pictures and sounds; the program that draws them is Falcon’s."
      />

      <div className="client-grid">
        <figure className="client-shot" data-reveal>
          <div className="frame-bar">
            <span className="frame-name">falcon.exe</span>
            <span className="frame-meta">title screen</span>
          </div>
          <img src="/title.jpg" alt="Falcon’s title screen" width="1600" height="900" loading="lazy" />
          <figcaption>The title screen, drawn from your own game files</figcaption>
        </figure>

        <div className="client-points" data-reveal>
          {points.map((p, i) => (
            <article className="client-point" key={p.title}>
              <span className="point-index">{String(i + 1).padStart(2, '0')}</span>
              <h3>{p.title}</h3>
              <p>{p.text}</p>
            </article>
          ))}
          <p className="client-note">
            The screens, the font and the sounds come from the copy of the game on your PC. What is on this page is Falcon’s own picture of it.
          </p>
        </div>
      </div>
    </Section>
  );
}
