/** A plain-English step of a session: a tool call, a result, a supervisor action. Times are Unix seconds. */
export type LiveEvent = { t: number; text: string; kind: 'step' | 'result' | 'info' | 'say' | 'error' }

/** One session of a supervisor round, as tools/supervisor.py writes it to build/supervisor/<round>/live.json. */
export type LiveSession = {
  name: string
  tu: string
  vas: string[]
  start_score: number
  score: number | null
  best: number | null
  state: 'queued' | 'running' | 'checking' | 'landing' | 'done' | 'error'
  turns: number
  last: string
  status: string
  cache_read: number
  seconds: number
  stopped: string
  landed: string
  started: number | null
  events?: LiveEvent[]
  scores?: number[]
  /** the model of the phase running now (a round with --escalate runs a second, stronger one on a miss) */
  model?: string
}

/** build/supervisor/<round>/live.json: one round, running or finished. */
export type Live = {
  round: string
  model: string
  slots: number
  soft_turns?: number
  started: number
  updated: number
  done: boolean
  sessions: Record<string, LiveSession>
}

/** build/supervisor/<round>/map.json: every game function in address order, one status letter each (M, N, '.'). */
export type GameMap = { updated: number; vas: string[]; status: string }

declare module 'claude-code' {
  interface PluginState {
    /** rounds: the rounds on show (running, or finished in the last half hour; else the latest), newest first;
     *  view: where they are drawn: a pane (vertical), a band above the prompt (horizontal), or nowhere */
    'supervisor-pane': { rounds: Live[]; map: GameMap | null; view: 'pane' | 'band' | 'off' }
  }
}
