import type { ReactNode } from 'react';
import type { FeatureIconName } from './data';

// Small line icons, drawn square to match the page. One shared stroke, so the grid stays even.

export function Arrow({ className }: { className?: string }) {
  return (
    <svg className={className} width="16" height="16" viewBox="0 0 16 16" fill="none" aria-hidden="true" focusable="false">
      <path d="M2.5 8h11M9 3.5 13.5 8 9 12.5" stroke="currentColor" strokeWidth="1.4" />
    </svg>
  );
}

export function Download() {
  return (
    <svg width="16" height="16" viewBox="0 0 16 16" fill="none" aria-hidden="true" focusable="false">
      <path d="M8 2v8.5M4.5 7.5 8 11l3.5-3.5M2.5 13.5h11" stroke="currentColor" strokeWidth="1.4" />
    </svg>
  );
}

export function GitHub() {
  return (
    <svg width="17" height="17" viewBox="0 0 16 16" fill="currentColor" aria-hidden="true" focusable="false">
      <path d="M8 0a8 8 0 0 0-2.53 15.59c.4.07.55-.17.55-.38v-1.35c-2.23.48-2.7-1.07-2.7-1.07-.36-.92-.89-1.16-.89-1.16-.73-.5.06-.49.06-.49.8.06 1.23.83 1.23.83.72 1.23 1.88.87 2.34.67.07-.52.28-.88.51-1.08-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82a7.6 7.6 0 0 1 4 0c1.53-1.03 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.28.82 2.15 0 3.07-1.87 3.75-3.65 3.94.29.25.54.73.54 1.48v2.2c0 .21.15.46.55.38A8 8 0 0 0 8 0Z" />
    </svg>
  );
}

export function Bolt() {
  return (
    <svg width="14" height="14" viewBox="0 0 16 16" fill="none" aria-hidden="true" focusable="false">
      <path d="M9 1.5 3.5 9H7l-.5 5.5L13 7H9l.5-5.5Z" stroke="currentColor" strokeWidth="1.3" strokeLinejoin="miter" />
    </svg>
  );
}

const paths: Record<FeatureIconName, ReactNode> = {
  menus: (
    <>
      <rect x="3" y="3.5" width="18" height="17" />
      <path d="M3 8.5h18M7.5 12h6M7.5 16h9" />
    </>
  ),
  terrain: (
    <>
      <path d="M2 20 9 8l4.5 7.5M11.5 20 16 12l6 8" />
      <path d="M2 20h20" />
    </>
  ),
  caves: (
    <>
      <path d="m12 2.5 8 6.5-8 12-8-12 8-6.5Z" />
      <path d="M4 9h16M12 2.5 9 9l3 12M12 2.5 15 9l-3 12" />
    </>
  ),
  dimensions: (
    <>
      <path d="M4.5 21V8a7.5 7.5 0 0 1 15 0v13" />
      <path d="M8.5 21V9a3.5 3.5 0 0 1 7 0v12" />
      <path d="M2 21h20" />
    </>
  ),
  survival: (
    <>
      <path d="m4 20 9-9M8 11l5 5M14 3.5l6.5 6.5-2.5 2.5L11.5 6l2.5-2.5Z" />
    </>
  ),
  multiplayer: (
    <>
      <circle cx="8" cy="7" r="3" />
      <circle cx="17" cy="9.5" r="2.5" />
      <path d="M2.5 20c0-3.5 2.5-6 5.5-6s5.5 2.5 5.5 6M14 14.5c2.6 0 4.5 2 4.5 4.5" />
    </>
  ),
  shaders: (
    <>
      <circle cx="12" cy="12" r="4" />
      <path d="M12 1.5v3M12 19.5v3M1.5 12h3M19.5 12h3M4.6 4.6l2.1 2.1M17.3 17.3l2.1 2.1M4.6 19.4l2.1-2.1M17.3 6.7l2.1-2.1" />
    </>
  ),
  lod: (
    <>
      <path d="M2 18h20M2 13.5h20M3.5 9h17M6 4.5h12" />
      <path d="M7 18v-4.5M12 13.5V9M17 9V4.5" />
    </>
  ),
  saving: (
    <>
      <rect x="3" y="3.5" width="18" height="17" />
      <path d="M7 3.5v6h8v-6M7 20.5v-7h10v7" />
    </>
  ),
  graphics: (
    <>
      <rect x="5.5" y="5.5" width="13" height="13" />
      <rect x="9" y="9" width="6" height="6" />
      <path d="M9 2.5v3M15 2.5v3M9 18.5v3M15 18.5v3M2.5 9h3M2.5 15h3M18.5 9h3M18.5 15h3" />
    </>
  ),
  native: (
    <>
      <path d="M13.5 2 5 13h6l-1 9 8.5-11h-6l1-9Z" />
    </>
  ),
  account: (
    <>
      <path d="M12 2.5 20 6v6c0 5-3.5 8.2-8 9.5-4.5-1.3-8-4.5-8-9.5V6l8-3.5Z" />
      <path d="m8 12 3 3 5-5.5" />
    </>
  ),
};

export function FeatureIcon({ name }: { name: FeatureIconName }) {
  return (
    <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.3" aria-hidden="true" focusable="false">
      {paths[name]}
    </svg>
  );
}
