import { expect, mock, test } from 'claude-code/testing'
import type { On } from 'claude-code'

import type { GameMap, Live } from '../types'

const now = Date.now() / 1000
const doc: Live = {
  round: 'sv9',
  model: 'opus',
  slots: 2,
  soft_turns: 14,
  started: now - 120,
  updated: now - 1,
  done: false,
  sessions: {
    sv9_01: {
      name: 'sv9_01', tu: 'render/createshape.cpp', vas: ['0x3bfb0'], start_score: 19, score: 0, best: 0,
      state: 'done', turns: 9, last: '', status: 'MATCH', cache_read: 410000, seconds: 110, stopped: '',
      landed: 'yes', started: now - 110, events: [], scores: [12, 0],
    },
    sv9_02: {
      name: 'sv9_02', tu: 'frontend/widgets/carstats.cpp', vas: ['0xc07e0'], start_score: 20, score: 17, best: 17,
      state: 'running', turns: 7, last: 'Bash: python tools/tryfn.py 0xc07e0', status: '', cache_read: 300000,
      seconds: 60, stopped: '', landed: '', started: now - 60, scores: [18, 17],
      events: [
        { t: now - 50, text: 'Reading the source: frontend/widgets/carstats.cpp', kind: 'step' },
        { t: now - 30, text: 'Result: score 17, down from 18: a new best (lower is closer; 0 is a match)', kind: 'result' },
        { t: now - 5, text: 'Compiling the file and comparing the function with the original', kind: 'step' },
      ],
    },
    sv9_03: {
      name: 'sv9_03', tu: 'race/playerflow.cpp', vas: ['0x167bf0'], start_score: 21, score: null, best: null,
      state: 'queued', turns: 0, last: '', status: '', cache_read: 0, seconds: 0, stopped: '', landed: '', started: null,
    },
  },
}
const gm: GameMap = { updated: now - 100, vas: ['0x3bfb0', '0x167bf0', '0xc07e0', '0x11000'], status: 'NN.M' }

// The engine beneath the plugin: the two files answered from memory by path (or missing), the command registry
// accepting, and the mocked clock moved past one poll.
const written: Record<string, string> = {}
const ran: string[][] = []

async function start($: any, on: On, files: Record<string, string>) {
  const clock = mock.clock(on)
  on('fs.write', (_$, e) => {
    written[e.path.replaceAll('\\', '/')] = e.text
    files[e.path.replaceAll('\\', '/').replace(/^.*?(build\/supervisor\/)/, '$1')] = e.text
    return { value: undefined }
  })
  on('process.run', (_$, e) => {
    ran.push([...e.argv])
    return { value: { exitCode: 0, stdout: 'started round sv9 (pid 1): 3 functions scoring 17-45', stderr: '',
      isStdoutTruncated: false, isStderrTruncated: false } }
  })
  on('fs.read', (_$, e) => {
    // the engine hands the hook the path resolved against the working directory
    const path = e.path.replaceAll('\\', '/')
    const text = Object.entries(files).find(([k]) => path.endsWith(k))?.[1]
    if (text === undefined) throw new Error(`ENOENT ${e.path}`)
    return { value: text }
  })
  on('fs.list', () => {
    const dirs = [...new Set(Object.keys(files).map(k => k.split('/')[2] ?? ''))].filter(Boolean)
    if (!dirs.length) throw new Error('ENOENT build/supervisor')
    return { value: dirs.map(name => ({ name, kind: 'dir' as const, size: 0, mtimeMs: 0, isLink: false })) }
  })
  on('command.register', (_$, e) => ({ value: { command: e.name } }))
  on('ui.status', () => ({ value: undefined }))
  on('ui.toast', () => ({ value: undefined }))
  on('ui.open', () => ({ value: { isPlaced: true } }))
  on('ui.close', () => ({ value: undefined }))
  on('session.start', (_$, e) => ({ cwd: e.cwd }))
  await $.session.start({ cwd: 'C:/repo', surface: null, isInteractive: false })
  await clock.advance(2100)
}

// what a docked pane's instance carries
const PANE_PROPS = { title: 'Supervisor', isFocused: false, bodyColumns: 100, placement: 'dock', scroll: { offset: 0, bodyRows: 30 }, view: {} } as const
const FILES = { 'build/supervisor/sv9/live.json': JSON.stringify(doc), 'build/supervisor/sv9/map.json': JSON.stringify(gm) }

for (const surface of ['terminal', 'desktop'] as const) {
  test(`pane narrates the round (${surface})`, async ($, on) => {
    await start($, on, FILES)
    const ui = await $.ui.mount({ plugin: 'supervisor-pane', surface, component: 'Pane', requestId: 'supervisor', props: PANE_PROPS })
    expect(await ui.find({ text: /Round sv9 · opus · 2 at a time · 1\/3 done · 1 MATCH/ })).toBeDefined()
    expect(await ui.find({ text: /turn 7 of ~14/ })).toBeDefined()
    expect(await ui.find({ text: /score 20 → 18 → 17/ })).toBeDefined()
    expect(await ui.find({ text: /now: Compiling the file and comparing/ })).toBeDefined()
    expect(await ui.find({ text: /a new best/ })).toBeDefined()
    expect(await ui.find({ text: /sv9_01 0x3bfb0 render/createshape\.cpp: MATCH \(19 → 0\) in 9 turns/ })).toBeDefined()
    expect(await ui.find({ text: /Queued: sv9_03 0x167bf0 \(score 21\)/ })).toBeDefined()
    expect(await ui.find({ text: /1 matching · 2 not yet · 1 untried of 4 game functions/ })).toBeDefined()
  })

  test(`pane says how to start a round when there is none (${surface})`, async ($, on) => {
    await start($, on, {})
    const ui = await $.ui.mount({ plugin: 'supervisor-pane', surface, component: 'Pane', requestId: 'supervisor', props: PANE_PROPS })
    expect(await ui.find({ text: /No supervisor round yet/ })).toBeDefined()
  })
}

const BAND_PROPS = { hasSurvey: false, isWorking: false, maxRows: 12, bodyColumns: 120, scroll: { offset: 0, bodyRows: 12 }, view: {} } as const

for (const surface of ['terminal', 'desktop'] as const) {
  test(`/supervisor band draws the rounds as a band above the prompt (${surface})`, async ($, on) => {
    await start($, on, FILES)
    const ran = await $.command.run({ command: 'supervisor', args: 'band' } as any)
    expect(JSON.stringify(ran)).toContain('band above the prompt')
    const ui = await $.ui.mount({ plugin: 'supervisor-pane', surface, component: 'AbovePrompt', props: BAND_PROPS })
    expect(await ui.find({ text: /Supervisor · sv9 1\/3 · 1 MATCH · sv9_02 t7 17/ })).toBeDefined()
    expect(await ui.find({ text: /▶ sv9_02 0xc07e0 carstats\.cpp/ })).toBeDefined()
    expect(await ui.find({ text: /t7\/~14 · .* · score 20 → 18 → 17/ })).toBeDefined()
    expect(await ui.find({ text: /Compiling the file and comparing/ })).toBeDefined()
    expect(await ui.find({ text: /Done: sv9_01 ✓ 19→0/ })).toBeDefined()
    expect(await ui.find({ key: 'to-pane' })).toBeDefined()
  })
}

test('/supervisor config saves settings the supervisor reads, and refuses what it cannot take', async ($, on) => {
  await start($, on, { ...FILES })
  const shown = await $.command.run({ command: 'supervisor', args: 'config' } as any)
  expect(JSON.stringify(shown)).toContain('8 functions scoring 17-45')
  const saved = await $.command.run({ command: 'supervisor', args: 'config model=sonnet escalate=opus count=3 land=false' } as any)
  expect(JSON.stringify(saved)).toContain('3 functions scoring 17-45, 2 at a time, sonnet, escalating to opus')
  const file = Object.entries(written).find(([k]) => k.endsWith('build/supervisor/config.json'))?.[1] ?? '{}'
  expect(JSON.parse(file)).toMatchObject({ model: 'sonnet', escalate: 'opus', count: 3, land: false })
  const bad = await $.command.run({ command: 'supervisor', args: 'config count=lots' } as any)
  expect(JSON.stringify(bad)).toContain('count needs a whole number')
})

test('/supervisor start launches a detached round with one-round overrides and shows the band', async ($, on) => {
  await start($, on, { ...FILES })
  const said = await $.command.run({ command: 'supervisor', args: 'start count=3 soft-turns=10 land=false' } as any)
  expect(JSON.stringify(said)).toContain('started round sv9')
  const argv = ran[ran.length - 1] ?? []
  expect(argv.slice(0, 5)).toEqual(['python', 'tools/supervisor.py', '--round', 'auto', '--detach'])
  expect(argv).toContain('--no-land')
  expect(argv.join(' ')).toContain('--count 3')
  expect(argv.join(' ')).toContain('--soft-turns 10')
  const ui = await $.ui.mount({ plugin: 'supervisor-pane', surface: 'terminal', component: 'AbovePrompt', props: BAND_PROPS })
  expect(await ui.find({ key: 'to-pane' })).toBeDefined()
})

test('the band leaves the engine its own until it is asked for', async ($, on) => {
  on('ui.render', { component: 'AbovePrompt' }, ($, e) => {
    const { Text } = $.ui.resolve(e)
    return <Text>engine band</Text>
  })
  await start($, on, FILES)
  const ui = await $.ui.mount({ plugin: 'supervisor-pane', surface: 'terminal', component: 'AbovePrompt', props: BAND_PROPS })
  expect(await ui.find({ text: /engine band/ })).toBeDefined()
  expect(await ui.find({ text: /Supervisor/ })).toBeUndefined()
})

test('the terminal draws the overview map as a Raster', async ($, on) => {
  await start($, on, FILES)
  const ui = await $.ui.mount({ plugin: 'supervisor-pane', surface: 'terminal', component: 'Pane', requestId: 'supervisor', props: PANE_PROPS })
  expect(await ui.find({ type: 'Raster', key: 'map' })).toBeDefined()
})
