import { useCallback, useEffect, useState } from 'react';
import { call } from '../bridge';
import { Cross, Play, Spinner, User } from '../icons';
import { dashedUuid } from '../format';
import type { OfflineAccount } from '../types';
import { ErrorCard } from './ErrorCard';

/** Play without a Microsoft account: choose or create a local profile, then launch Falcon offline. */
export function OfflineProfiles({ onChooseMicrosoft }: { onChooseMicrosoft: () => void }) {
  const [accounts, setAccounts] = useState<OfflineAccount[]>([]);
  const [selected, setSelected] = useState<string | null>(null);
  const [creating, setCreating] = useState(false);
  const [newName, setNewName] = useState('');
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const load = useCallback(() => {
    call<{ accounts: OfflineAccount[] }>('getOfflineAccounts')
      .then((result) => setAccounts(result.accounts ?? []))
      .catch(() => setAccounts([]));
  }, []);
  useEffect(() => { load(); }, [load]);

  const selectedAccount = accounts.find((a) => a.uuid === selected) ?? null;

  const createProfile = async () => {
    const name = newName.trim();
    if (!name) return;
    setBusy(true);
    setError(null);
    try {
      const result = await call<{ uuid: string; name: string; createdAt: number; lastUsed: number }>(
        'createOfflineProfile',
        { name }
      );
      setAccounts((prev) => [...prev, result]);
      setSelected(result.uuid);
      setCreating(false);
      setNewName('');
    } catch (e: unknown) {
      setError(e instanceof Error ? e.message : 'Could not create the profile.');
    } finally {
      setBusy(false);
    }
  };

  const deleteProfile = async (uuid: string) => {
    if (!window.confirm('Delete this offline profile?')) return;
    setBusy(true);
    setError(null);
    try {
      await call('deleteOfflineProfile', { uuid });
      setAccounts((prev) => prev.filter((a) => a.uuid !== uuid));
      if (selected === uuid) setSelected(null);
    } catch (e: unknown) {
      setError(e instanceof Error ? e.message : 'Could not delete the profile.');
    } finally {
      setBusy(false);
    }
  };

  const playOffline = async () => {
    if (!selected) return;
    setBusy(true);
    setError(null);
    try {
      await call('launchOffline', { uuid: selected });
    } catch (e: unknown) {
      setError(e instanceof Error ? e.message : 'Could not start Falcon offline.');
    } finally {
      setBusy(false);
    }
  };

  return (
    <main className="page centered">
      <div className="auth-stack wide">
        <section className="auth-card">
          <div className="auth-header" style={{ display: 'flex', alignItems: 'center', gap: 10, justifyContent: 'space-between', width: '100', marginBottom: 6 }}>
            <button className="btn text" onClick={onChooseMicrosoft}>
              ← Back to Microsoft sign-in
            </button>
            <h1>Play offline</h1>
          </div>
          <p className="muted" style={{ textAlign: 'left', marginBottom: 16 }}>
            Create a local profile to play Falcon without a Microsoft account. Singleplayer works offline, and multiplayer joins servers that do not check accounts.
          </p>

          {creating ? (
            <div style={{ display: 'flex', flexDirection: 'column', gap: 10, textAlign: 'left' }}>
              <label style={{ fontSize: '12.5px', color: 'var(--muted)', fontWeight: '600' }}>Profile name</label>
              <input
                autoFocus
                value={newName}
                onChange={(e) => setNewName(e.target.value)}
                onKeyDown={(e) => e.key === 'Enter' && createProfile()}
                maxLength={50}
                placeholder="e.g. Alex"
                style={{
                  width: '100%',
                  height: 36,
                  padding: '0 12px',
                  borderRadius: 12,
                  border: '1px solid var(--line)',
                  background: 'var(--super)',
                  color: 'var(--text)',
                  fontSize: '13.5px',
                }}
              />
              <div className="btn-row">
                <button className="btn brand" disabled={busy || !newName.trim()} onClick={createProfile}>
                  {busy ? <Spinner size={16} /> : 'Create'}
                </button>
                <button className="btn" onClick={() => setCreating(false)}>Cancel</button>
              </div>
            </div>
          ) : (
            <>
              <div style={{ textAlign: 'left', marginBottom: 12 }}>
                {accounts.length === 0 ? (
                  <p className="muted">No offline profiles yet. Create one to play offline.</p>
                ) : (
                  <ul style={{ padding: 0, margin: 0, listStyle: 'none', display: 'flex', flexDirection: 'column', gap: 8 }}>
                    {accounts.map((a) => {
                      const active = selected === a.uuid;
                      return (
                        <li key={a.uuid} style={{ display: 'flex', alignItems: 'center', gap: 10, padding: '10px 14px', borderRadius: 12, background: active ? 'var(--brand-soft)' : 'var(--super)', border: active ? '1px solid var(--brand-line)' : '1px solid var(--line)', cursor: 'pointer' }}>
                          <button
                            type="button"
                            onClick={() => setSelected(active ? null : a.uuid)}
                            aria-pressed={active}
                            style={{
                              display: 'flex',
                              alignItems: 'center',
                              gap: 10,
                              flex: 1,
                              background: 'none',
                              border: 0,
                              color: active ? 'var(--brand)' : 'var(--text)',
                              fontWeight: 600,
                              fontSize: '14px',
                              cursor: 'pointer',
                              textAlign: 'left',
                              padding: 0,
                              margin: 0,
                            }}
                          >
                            <User size={22} style={{ flex: 'none' }} />
                            <span style={{ flex: 1, minWidth: 0, overflow: 'hidden', textOverflow: 'ellipsis', whiteSpace: 'nowrap' }}>{a.name}</span>
                          </button>
                          <button
                            type="button"
                            aria-label={`Delete ${a.name}`}
                            onClick={(e) => { e.stopPropagation(); deleteProfile(a.uuid); }}
                            title="Delete profile"
                            style={{
                              flex: 'none',
                              background: 'rgba(255, 73, 110, 0.13)',
                              color: '#ff7f98',
                              border: 0,
                              borderRadius: 10,
                              width: 32,
                              height: 32,
                              cursor: 'pointer',
                              display: 'grid',
                              placeItems: 'center',
                            }}
                          >
                            <Cross size={14} />
                          </button>
                        </li>
                      );
                    })}
                  </ul>
                )}
              </div>

              <div className="btn-row" style={{ justifyContent: 'flex-start', marginBottom: 16 }}>
                <button className="btn" onClick={() => setCreating(true)} style={{ display: 'flex', alignItems: 'center', gap: 8 }}>
                  <span style={{ fontSize: '18px', lineHeight: 1, color: 'var(--brand)' }}>&nbsp;+&nbsp;</span>
                  New profile
                </button>
              </div>

              {selectedAccount && (
                <div style={{ paddingTop: 10, textAlign: 'left' }}>
                  <p className="muted" style={{ marginBottom: 8 }}>
                    Selected profile: <strong>{selectedAccount.name}</strong> ({dashedUuid(selectedAccount.uuid)})
                  </p>
                  <button className="btn brand large" disabled={busy} onClick={playOffline} style={{ width: '100%' }}>
                    {busy ? <Spinner size={18} /> : <Play size={18} />}
                    Play offline
                  </button>
                </div>
              )}

              {error && <ErrorCard error={{ code: 'offline', message: error }} onRetry={load} retryLabel="Try again" />}
            </>
          )}
        </section>
      </div>
    </main>
  );
}
