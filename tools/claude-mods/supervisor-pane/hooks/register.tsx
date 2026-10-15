import { atom, read, update } from 'claude-code'
import type { EngineInterface, Register } from 'claude-code'

import type { GameMap, Live, LiveEvent, LiveSession } from '../types'

// tools/supervisor.py writes build/supervisor/<round>/live.json and map.json (atomically) while a round runs; the
// session's working directory is the repo. Several supervisors may run at once: every round on show is drawn.
// Two views of the same data, switched any time (/supervisor pane|band|switch|off, or the buttons in each view):
// a pane (vertical: docked beside the transcript, or inline) and a band above the prompt (horizontal, full width).
const ROOT_DIR = 'build/supervisor'
const PANE = 'supervisor'
const TITLE = 'Supervisor'
const POLL_MS = 2000
const SHOW_FINISHED_S = 1800 // a finished round stays on show this long
const rounds = atom({ plugin: 'supervisor-pane', key: 'rounds' } as const, [] as Live[])
const gameMap = atom({ plugin: 'supervisor-pane', key: 'map' } as const, null as GameMap | null)
const view = atom({ plugin: 'supervisor-pane', key: 'view' } as const, 'off' as 'pane' | 'band' | 'off')

// overview map colours (0x00RRGGBB)
const C = {
  matching: 0x2ea043,
  partly: 0x1b5e30,
  nonmatching: 0x9e6a03,
  untried: 0x30363d,
  running: 0xff7bd5,
  queued: 0x8a63d2,
  wonNow: 0x7ee787,
  blank: 0x0d1117,
}
const HALF = 0x2580 // '▀': foreground paints the upper half of a cell, background the lower

const isMatch = (s: LiveSession) => s.status.split(' ').includes('MATCH')
const isActive = (s: LiveSession) => s.state === 'running' || s.state === 'checking' || s.state === 'landing'
const isFinished = (s: LiveSession) => s.state === 'done' || s.state === 'error'
const nowS = () => Date.now() / 1000
const ago = (t: number) => {
  const s = Math.max(0, Math.round(nowS() - t))
  return s < 90 ? `${s}s` : s < 5400 ? `${Math.round(s / 60)}m` : `${Math.round(s / 3600)}h`
}
const dur = (s: number) => (s < 90 ? `${Math.round(s)}s` : `${Math.floor(s / 60)}m${String(Math.round(s % 60)).padStart(2, '0')}s`)
const file = (tu: string) => tu.split('/').pop() ?? tu
const trail = (s: LiveSession) => [s.start_score, ...(s.scores ?? [])].slice(-9).join(' → ')
const elapsed = (s: LiveSession) => dur(s.started ? nowS() - s.started : s.seconds)

/** A round whose supervisor stopped writing without finishing (killed) stops counting as live after 5 minutes. */
const isLive = (doc: Live) => !doc.done && nowS() - doc.updated < 300

function summary(doc: Live): string {
  const ss = Object.values(doc.sessions)
  const done = ss.filter(isFinished).length
  const matched = ss.filter(isMatch).length
  const running = ss.filter(s => s.state === 'running').map(s => `${s.name} t${s.turns}${s.score != null ? ` ${s.score}` : ''}`)
  return `${doc.round} ${done}/${ss.length} · ${matched} MATCH` + (running.length ? ` · ${running.join(', ')}` : doc.done ? ' · done' : '')
}

/** What a finished session came to, in a sentence. */
function outcome(s: LiveSession): string {
  const took = `${s.turns} turns, ${dur(s.seconds)}`
  if (s.state === 'error') return `failed: ${s.last}`
  if (isMatch(s)) return `MATCH (${s.start_score} → 0) in ${took}`
  const best = s.best ?? s.score
  const moved = best != null && best < s.start_score ? `improved ${s.start_score} → ${best}` : `no improvement (${s.start_score})`
  return `${moved} in ${took}${s.stopped ? ', budget spent' : ''}`
}

/** The same in a few words, for the band's one-line list. */
function outcomeShort(s: LiveSession): string {
  if (s.state === 'error') return '✗ failed'
  if (isMatch(s)) return `✓ ${s.start_score}→0`
  const best = s.best ?? s.score
  return best != null && best < s.start_score ? `· ${s.start_score}→${best}` : `· ${s.start_score} no change`
}

const evColor = (ev: LiveEvent) =>
  ev.kind === 'error' ? 'error'
    : ev.kind === 'result' ? (/MATCH|new best|^Landed/.test(ev.text) && !/still differs/.test(ev.text) ? 'success' : 'text')
      : undefined

/** One Raster cell's colour for a run of functions: a running or queued target wins, then how much matches. */
function cellColor(letters: string, flags: (number | undefined)[]): number {
  if (!letters.length) return C.blank
  if (flags.includes(C.running)) return C.running
  if (flags.includes(C.wonNow)) return C.wonNow
  if (flags.includes(C.queued)) return C.queued
  const m = [...letters].filter(c => c === 'M').length
  if (m === letters.length) return C.matching
  if (m > 0) return C.partly
  return letters.includes('N') ? C.nonmatching : C.untried
}

function mapCells(gm: GameMap, docs: Live[], columns: number, rows: number): string {
  const n = gm.status.length
  const per = Math.max(1, Math.ceil(n / (columns * rows * 2)))
  const flag = new Map<string, number>()
  for (const doc of docs) {
    for (const s of Object.values(doc.sessions)) {
      const c = isActive(s) ? C.running : isMatch(s) ? C.wonNow : s.state === 'queued' ? C.queued : undefined
      if (c !== undefined) for (const va of s.vas) flag.set(va, c)
    }
  }
  const color = (slot: number) => {
    const a = slot * per
    if (a >= n) return C.blank
    const b = Math.min(n, a + per)
    return cellColor(gm.status.slice(a, b), gm.vas.slice(a, b).map(v => flag.get(v)))
  }
  const words = new Uint32Array(columns * rows * 3)
  for (let r = 0; r < rows; r++) {
    for (let c = 0; c < columns; c++) {
      // slots run left to right along each half-row, top half first
      const i = (r * columns + c) * 3
      words[i] = HALF
      words[i + 1] = color(r * 2 * columns + c)
      words[i + 2] = color((r * 2 + 1) * columns + c)
    }
  }
  return (new Uint8Array(words.buffer) as unknown as { toBase64(): string }).toBase64()
}

function mapCounts(gm: GameMap): string {
  const m = [...gm.status].filter(c => c === 'M').length
  const nm = [...gm.status].filter(c => c === 'N').length
  return `${m} matching · ${nm} not yet · ${gm.status.length - m - nm} untried of ${gm.status.length} game functions`
}

// ---- round settings: build/supervisor/config.json, read by tools/supervisor.py as its defaults ----
const CONFIG_PATH = `${ROOT_DIR}/config.json`
type Settings = {
  model: string; escalate: string | null; escalate_max: number | null; scores: string; count: number; slots: number
  soft_turns: number; min_turns: number; max_turns: number; land: boolean
}
const DEFAULTS: Settings = {
  model: 'opus', escalate: null, escalate_max: null, scores: '17-45', count: 8, slots: 2,
  soft_turns: 14, min_turns: 7, max_turns: 24, land: true,
}
const INT_KEYS = ['escalate_max', 'count', 'slots', 'soft_turns', 'min_turns', 'max_turns'] as const
const KEYS = Object.keys(DEFAULTS) as (keyof Settings)[]

async function loadSettings($: EngineInterface): Promise<Settings> {
  try {
    return { ...DEFAULTS, ...(JSON.parse(await $.fs.read(CONFIG_PATH)) as Partial<Settings>) }
  } catch {
    return { ...DEFAULTS }
  }
}

/** `key=value` words (dashes or underscores) into settings changes; an error message for anything it can't take. */
function parseSettings(words: string[]): { changes: Partial<Settings>; error?: string } {
  const changes: Record<string, unknown> = {}
  for (const w of words) {
    const m = /^([a-z_-]+)=(.*)$/i.exec(w)
    if (!m) return { changes, error: `"${w}" is not key=value` }
    const key = (m[1] ?? '').toLowerCase().replaceAll('-', '_') as keyof Settings
    const raw = m[2] ?? ''
    if (!KEYS.includes(key)) return { changes, error: `unknown setting "${key}" (settings: ${KEYS.join(', ')})` }
    if ((INT_KEYS as readonly string[]).includes(key)) {
      if (key === 'escalate_max' && /^(none|off|)$/i.test(raw)) { changes[key] = null; continue }
      const n = Number(raw)
      if (!Number.isInteger(n) || n < 0) return { changes, error: `${key} needs a whole number, not "${raw}"` }
      changes[key] = n
    } else if (key === 'land') {
      if (!/^(true|false|yes|no|on|off)$/i.test(raw)) return { changes, error: `land is true or false, not "${raw}"` }
      changes[key] = /^(true|yes|on)$/i.test(raw)
    } else if (key === 'escalate') {
      changes[key] = /^(none|off|no|)$/i.test(raw) ? null : raw
    } else if (key === 'scores') {
      if (!/^\d+-\d+$/.test(raw)) return { changes, error: `scores is a range like 17-45, not "${raw}"` }
      changes[key] = raw
    } else {
      changes[key] = raw
    }
  }
  return { changes: changes as Partial<Settings> }
}

function describeSettings(s: Settings): string {
  const esc = s.escalate ? `, escalating to ${s.escalate}${s.escalate_max != null ? ` at score <= ${s.escalate_max}` : ''}` : ''
  return `${s.count} functions scoring ${s.scores}, ${s.slots} at a time, ${s.model}${esc}; soft stop ${s.soft_turns}, ` +
    `nudge below ${s.min_turns}, hard stop ${s.max_turns}; ${s.land ? 'landing results' : 'not landing'}`
}

/** The supervisor's flags for settings that differ from the saved ones (a one-round override). */
function overrideFlags(c: Partial<Settings>): string[] {
  const out: string[] = []
  for (const [k, v] of Object.entries(c)) {
    if (k === 'land') out.push(v ? '--land' : '--no-land')
    else if (v === null) { if (k === 'escalate') out.push('--escalate', 'none') }
    else out.push(`--${k.replaceAll('_', '-')}`, String(v))
  }
  return out
}

/** Show the rounds as a pane, as a band above the prompt, or not at all. */
async function show($: EngineInterface, v: 'pane' | 'band' | 'off') {
  if (v !== 'pane') await $.ui.close({ id: PANE })
  await update($, view, () => v)
  if (v === 'pane') await $.ui.open({ id: PANE, title: TITLE })
}

export const register: Register = on => {
  on('session.start', async ($, e, next) => {
    await $.command.register({
      name: 'supervisor',
      description: 'Supervisor rounds (tools/supervisor.py): show them live, start one, or set the round settings',
      argumentHint: '[pane|band|switch|off] | start [key=value …] | config [key=value …]',
    })
    // module variables: a reload starts them over, so the first poll after a load raises no toasts
    let lastKey = ''
    let lastMap = -1
    let seen: Set<string> | null = null
    $.clock.every(POLL_MS, async () => {
      let names: string[] = []
      try {
        names = (await $.fs.list(ROOT_DIR)).filter(x => x.kind === 'dir').map(x => x.name)
      } catch {
        return // no build/supervisor yet
      }
      const all: Live[] = []
      for (const name of names) {
        try {
          all.push(JSON.parse(await $.fs.read(`${ROOT_DIR}/${name}/live.json`)) as Live)
        } catch {
          // an old round without a live view, or caught between the supervisor's writes
        }
      }
      all.sort((a, b) => b.updated - a.updated)
      const shown = all.filter(d => isLive(d) || nowS() - d.updated < SHOW_FINISHED_S)
      const docs = shown.length ? shown : all.slice(0, 1)
      const live = docs.filter(isLive)
      $.ui.status(live.length ? live.map(summary).join(' | ') : undefined)
      if (docs[0]) {
        try {
          const gm = JSON.parse(await $.fs.read(`${ROOT_DIR}/${docs[0].round}/map.json`)) as GameMap
          if (gm.updated !== lastMap) {
            lastMap = gm.updated
            await update($, gameMap, () => gm)
          }
        } catch {
          // no map for that round
        }
      }
      const key = docs.map(d => `${d.round}:${d.updated}`).join(',')
      if (key === lastKey) return
      lastKey = key
      await update($, rounds, () => docs)
      const matched = docs.flatMap(d => Object.values(d.sessions).filter(isMatch).map(s => ({ id: `${d.round}/${s.name}`, s })))
      if (seen === null) {
        seen = new Set(matched.map(m => m.id))
        return
      }
      for (const { id, s } of matched) {
        if (!seen.has(id)) {
          seen.add(id)
          $.ui.toast(`${s.name}: MATCH ${s.vas.join(' ')} (${s.tu})`)
        }
      }
    })
    return next(e)
  })

  on('command.run', { command: 'supervisor' }, async ($, e) => {
    const [verb = '', ...words] = e.args.trim().split(/\s+/).filter(Boolean)
    if (verb.toLowerCase() === 'config') {
      const cur = await loadSettings($)
      if (!words.length) {
        return { text: `Round settings (${CONFIG_PATH}): ${describeSettings(cur)}.\n` +
          `Change with /supervisor config key=value … (keys: ${KEYS.join(', ')}; escalate=none, land=false).` }
      }
      const { changes, error } = parseSettings(words)
      if (error) return { text: `Not changed: ${error}.` }
      const next = { ...cur, ...changes }
      await $.fs.write(CONFIG_PATH, JSON.stringify(next, null, 1) + '\n')
      return { text: `Saved. Rounds now run ${describeSettings(next)}.` }
    }
    if (verb.toLowerCase() === 'start') {
      const { changes, error } = parseSettings(words)
      if (error) return { text: `Not started: ${error}.` }
      const saved = await loadSettings($)
      // the supervisor reads its defaults from the config file: make sure there is one
      try {
        await $.fs.read(CONFIG_PATH)
      } catch {
        await $.fs.write(CONFIG_PATH, JSON.stringify(saved, null, 1) + '\n')
      }
      const r = await $.process.run(['python', 'tools/supervisor.py', '--round', 'auto', '--detach', ...overrideFlags(changes)],
        { timeoutMs: 120000 })
      const said = (r.stdout + r.stderr).trim()
      if (r.exitCode !== 0) return { text: `The supervisor did not start (exit ${r.exitCode}): ${said.slice(-600)}` }
      if ((await read($, view)) === 'off') await show($, 'band')
      return { text: said || 'Round started.' }
    }
    const arg = verb.toLowerCase()
    const cur = await read($, view)
    const want = arg === 'band' || arg === 'off' ? arg
      : arg === 'switch' || arg === 'toggle' ? (cur === 'pane' ? 'band' : 'pane')
        : 'pane'
    await show($, want)
    return {
      text: want === 'pane' ? 'Supervisor shown as a pane (/supervisor band for a strip above the prompt).'
        : want === 'band' ? 'Supervisor shown as a band above the prompt (/supervisor pane for the pane).'
          : 'Supervisor view hidden (/supervisor to show it again).',
    }
  })

  // the person closing the pane with its close mark hides the view
  on('ui.close', { id: PANE }, async ($, e, next) => {
    const r = await next(e)
    if ((await read($, view)) === 'pane') await update($, view, () => 'off')
    return r
  })

  // ---- the pane: vertical, one card per running session with its recent steps ----
  on('ui.render', { component: 'Pane', requestId: PANE }, async ($, e) => {
    const { Box, Text, Button } = $.ui.resolve(e)
    const docs = await read($, rounds)
    const gm = await read($, gameMap)
    const width = Math.max(30, Math.min(e.props.bodyColumns ?? 80, 160))
    const height = e.viewport?.rows ?? 40

    let map = null
    if (gm) {
      if (e.surface === 'terminal') {
        const { Raster } = $.ui.resolve(e)
        const rows = Math.max(3, Math.min(12, Math.floor(height * 0.25)))
        const per = Math.max(1, Math.ceil(gm.status.length / (width * rows * 2)))
        map = (
          <Box flexDirection="column">
            <Raster key="map" columns={width} rows={rows} cells={mapCells(gm, docs, width, rows)} />
            <Text>
              <Text color="#2ea043">▀ matching</Text> <Text color="#1b5e30">▀ partly</Text>{' '}
              <Text color="#9e6a03">▀ not yet</Text> <Text color="#484f58">▀ untried</Text>{' '}
              <Text color="#ff7bd5">▀ working now</Text> <Text color="#7ee787">▀ matched this round</Text>{' '}
              <Text color="#8a63d2">▀ queued</Text>
            </Text>
            <Text dimColor>
              {mapCounts(gm)} · {per > 1 ? `${per} functions per half-cell` : 'one function per half-cell'}, in address order
            </Text>
          </Box>
        )
      } else {
        map = <Text dimColor>{mapCounts(gm)}</Text>
      }
    }
    const toBand = <Button key="to-band" label="Show as a band above the prompt" onPress={() => show($, 'band')} />

    if (!docs.length) {
      return (
        <Box flexDirection="column">
          {toBand}
          {map}
          <Text dimColor>No supervisor round yet ({ROOT_DIR}/&lt;round&gt;/live.json not found).</Text>
          <Text dimColor>Start one: python tools/supervisor.py --round NAME --scores 17-45 --land</Text>
        </Box>
      )
    }

    const roundView = (doc: Live) => {
      const ss = Object.values(doc.sessions)
      const active = ss.filter(isActive)
      const finished = ss.filter(isFinished)
      const queued = ss.filter(s => s.state === 'queued')
      const matched = ss.filter(isMatch).length
      const reads = ss.reduce((n, s) => n + (s.cache_read || 0), 0)
      const budget = doc.soft_turns ?? 14
      const stopped = !doc.done && !isLive(doc)
      return (
        <Box flexDirection="column" marginTop={1}>
          <Text bold color={stopped ? 'error' : undefined}>
            Round {doc.round} · {doc.model} · {doc.slots} at a time · {finished.length}/{ss.length} done · {matched} MATCH
          </Text>
          <Text dimColor>
            started {ago(doc.started)} ago · updated {ago(doc.updated)} ago · {(reads / 1e6).toFixed(2)}M tokens re-read
            {doc.done ? ' · round finished' : stopped ? ' · supervisor stopped writing (killed?)' : ''}
          </Text>
          {active.map(s => {
            const evs = s.events ?? []
            const nowEv = evs[evs.length - 1]
            return (
              <Box flexDirection="column" marginTop={1}>
                <Text bold color="warning" wrap="truncate-end">
                  ▶ {s.name} · {s.vas.join(', ')} in {file(s.tu)} · {s.model ? `${s.model} · ` : ''}turn {s.turns} of ~{budget} · {elapsed(s)}
                </Text>
                <Text wrap="truncate-end">
                  {'  '}score {trail(s)}
                  <Text dimColor> (lower is closer; 0 is a match)</Text>
                </Text>
                {nowEv ? (
                  <Text color={evColor(nowEv) ?? 'warning'} wrap="wrap">
                    {'  '}now: {nowEv.text}
                  </Text>
                ) : (
                  <Text dimColor>{'  '}starting…</Text>
                )}
                {evs.slice(-6, -1).reverse().map(ev => (
                  <Text dimColor={evColor(ev) === undefined} color={evColor(ev)} wrap="truncate-end">
                    {'    '}{ago(ev.t).padStart(4)} ago  {ev.text}
                  </Text>
                ))}
              </Box>
            )
          })}
          {finished.length > 0 && (
            <Box flexDirection="column" marginTop={1}>
              <Text bold>Finished</Text>
              {finished.slice().reverse().map(s => (
                <Text color={isMatch(s) ? 'success' : s.state === 'error' ? 'error' : undefined} dimColor={!isMatch(s) && s.state !== 'error'} wrap="truncate-end">
                  {isMatch(s) ? '✓' : s.state === 'error' ? '✗' : '·'} {s.name} {s.vas.join(',')} {file(s.tu)}: {outcome(s)}
                  {s.landed && s.landed !== 'yes' ? ` · landing ${s.landed}` : ''}
                </Text>
              ))}
            </Box>
          )}
          {queued.length > 0 && (
            <Text dimColor wrap="truncate-end">
              Queued: {queued.map(s => `${s.name} ${s.vas.join(',')} (score ${s.start_score})`).join(' · ')}
            </Text>
          )}
        </Box>
      )
    }

    return (
      <Box flexDirection="column">
        {toBand}
        {map}
        {docs.map(roundView)}
      </Box>
    )
  })

  // ---- the band: horizontal, full width above the prompt, running sessions side by side ----
  on('ui.render', { component: 'AbovePrompt' }, async ($, e, next) => {
    if ((await read($, view)) !== 'band' || e.props.hasSurvey) return next(e)
    const { Box, Text, Button } = $.ui.resolve(e)
    const docs = await read($, rounds)
    const gm = await read($, gameMap)
    const width = Math.max(40, e.props.bodyColumns ?? 100)
    const room = Math.max(4, e.props.maxRows ?? 12)

    const header = (
      <Box flexDirection="row">
        <Text bold wrap="truncate-end">
          Supervisor{docs.length ? ' · ' + docs.map(summary).join(' | ') : ': no round yet'}{'  '}
        </Text>
        <Button key="to-pane" label="pane" onPress={() => show($, 'pane')} />
        <Text> </Text>
        <Button key="hide" label="hide" onPress={() => show($, 'off')} />
      </Box>
    )

    // the map gets what the rows allow after the header, three card rows and the finished line
    let map = null
    const mapRows = Math.min(3, room - 6)
    if (gm && mapRows >= 1 && e.surface === 'terminal') {
      const { Raster } = $.ui.resolve(e)
      map = <Raster key="band-map" columns={width} rows={mapRows} cells={mapCells(gm, docs, width, mapRows)} />
    }

    const sessions = docs.flatMap(d => Object.values(d.sessions).map(s => ({ d, s })))
    const active = sessions.filter(x => isActive(x.s))
    const finished = sessions.filter(x => isFinished(x.s))
    const queued = sessions.filter(x => x.s.state === 'queued')
    const cardW = active.length ? Math.max(24, Math.floor(width / active.length) - 1) : width

    return (
      <Box flexDirection="column">
        {header}
        {map}
        {active.length > 0 ? (
          <Box flexDirection="row">
            {active.map(({ d, s }) => {
              const evs = s.events ?? []
              const nowEv = evs[evs.length - 1]
              const lastResult = evs.slice().reverse().find(ev => ev.kind === 'result')
              return (
                <Box flexDirection="column" width={cardW} marginRight={1}>
                  <Text bold color="warning" wrap="truncate-end">
                    ▶ {s.name} {s.vas.join(',')} {file(s.tu)}
                  </Text>
                  <Text wrap="truncate-end">
                    {s.model ? `${s.model} ` : ''}t{s.turns}/~{d.soft_turns ?? 14} · {elapsed(s)} · score {trail(s)}
                  </Text>
                  <Text color={nowEv ? evColor(nowEv) ?? 'warning' : undefined} dimColor={!nowEv} wrap="truncate-end">
                    {nowEv ? nowEv.text : 'starting…'}
                  </Text>
                  {lastResult && lastResult !== nowEv ? (
                    <Text dimColor wrap="truncate-end">
                      {ago(lastResult.t)} ago: {lastResult.text}
                    </Text>
                  ) : null}
                </Box>
              )
            })}
          </Box>
        ) : (
          <Text dimColor>{docs.some(isLive) ? 'Between sessions…' : 'No session running.'}</Text>
        )}
        {(finished.length > 0 || queued.length > 0) && (
          <Text dimColor wrap="truncate-end">
            {finished.length ? 'Done: ' + finished.map(({ s }) => `${s.name} ${outcomeShort(s)}`).join('  ') : ''}
            {finished.length && queued.length ? '  ·  ' : ''}
            {queued.length ? `Queued: ${queued.map(({ s }) => s.name).join(' ')}` : ''}
          </Text>
        )}
      </Box>
    )
  })
}
