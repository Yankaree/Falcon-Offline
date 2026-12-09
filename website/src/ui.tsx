import type { ReactNode } from 'react';
import { Arrow, Download as DownloadIcon } from './icons';

export function SectionHead({ index, label, title, lead }: { index: string; label: string; title: ReactNode; lead?: ReactNode }) {
  return (
    <header className="sec-head" data-reveal>
      <div className="sec-label">
        <span className="sec-index">{index}</span>
        <span>{label}</span>
      </div>
      <div className="sec-main">
        <h2>{title}</h2>
        {lead ? <p className="sec-lead">{lead}</p> : null}
      </div>
    </header>
  );
}

export function Section({ id, children, alt = false }: { id?: string; children: ReactNode; alt?: boolean }) {
  return (
    <section className={alt ? 'section section-alt' : 'section'} id={id}>
      <div className="container">{children}</div>
    </section>
  );
}

type BtnProps = {
  href: string;
  children: ReactNode;
  variant?: 'primary' | 'solid' | 'ghost' | 'text';
  size?: 'md' | 'lg';
  download?: boolean;
  external?: boolean;
  className?: string;
};

export function Btn({ href, children, variant = 'solid', size = 'md', download = false, external = false, className = '' }: BtnProps) {
  if (variant === 'text') {
    return (
      <a className={`text-link ${className}`} href={href} {...(external ? { target: '_blank', rel: 'noreferrer' } : {})}>
        {children}
        <Arrow />
      </a>
    );
  }
  return (
    <a
      className={`btn btn-${variant} btn-${size} ${className}`}
      href={href}
      {...(download ? { download: true } : {})}
      {...(external ? { target: '_blank', rel: 'noreferrer' } : {})}
    >
      {download ? <DownloadIcon /> : null}
      <span>{children}</span>
    </a>
  );
}

export function Bar({
  label,
  value,
  decimals = 0,
  suffix,
  scale,
  falcon = false,
  note,
}: {
  label: string;
  value: number;
  decimals?: number;
  suffix: string;
  scale: number;
  falcon?: boolean;
  note?: string;
}) {
  const width = Math.max(2, Math.min(100, (value / scale) * 100));
  return (
    <div className="bar">
      <div className="bar-top">
        <span className="bar-label">{label}</span>
        <span className="bar-value">
          {value.toFixed(decimals)}
          <em>{suffix}</em>
        </span>
      </div>
      <div className="bar-track" role="img" aria-label={`${label}: ${value.toFixed(decimals)}${suffix}`}>
        <span className={falcon ? 'bar-fill falcon' : 'bar-fill'} style={{ width: `${width}%` }} />
      </div>
      {note ? <p className="bar-note">{note}</p> : null}
    </div>
  );
}
