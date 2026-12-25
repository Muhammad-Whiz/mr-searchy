#!/usr/bin/env node
'use strict';
// Cold-session per-mode runner: each mode gets its own electron launch with a
// fresh profile directory, so HTTP cache / DNS / TLS warmth cannot leak
// across modes. Merges the per-mode result files into one JSON.
const { spawnSync } = require('child_process');
const fs = require('fs');
const path = require('path');

const BROWSER_DIR = path.join(__dirname, '..');
const planPath = process.argv[2] || path.join(__dirname, 'plans', 'perf.json');
const plan = JSON.parse(fs.readFileSync(planPath, 'utf8'));
const DISPLAY = process.env.BB_TEST_DISPLAY || ':99';
const OUT_DIR = process.env.BB_TEST_OUT || path.join(BROWSER_DIR, 'test-results');

const merged = { name: plan.name || path.basename(planPath, '.json'), modes: [], failures: [] };

for (let i = 0; i < (plan.modes || [{ name: 'default' }]).length; i++) {
  const dataDir = `/tmp/blackbox-profile-${merged.name}-${i}`;
  fs.rmSync(dataDir, { recursive: true, force: true });
  const env = {
    ...process.env,
    DISPLAY,
    BLACKBOX_GLASS_CAP: process.env.BLACKBOX_GLASS_CAP || 'none',
    BLACKBOX_DATA_DIR: dataDir,
    BB_TEST_PLAN: path.resolve(planPath),
    BB_TEST_MODE_INDEX: String(i),
  };
  const r = spawnSync(path.join(BROWSER_DIR, 'node_modules', '.bin', 'electron'), ['.'], { env, stdio: 'pipe', timeout: 420000 });
  const log = (r.stdout || '').toString() + (r.stderr || '').toString();
  const line = log.split('\n').find(l => l.includes('HARNESS-DONE'));
  console.log(`[mode ${i}] ${line || 'NO-HARNESS-LINE exit=' + r.status}`);
  const resFile = path.join(OUT_DIR, `${merged.name}-${plan.modes[i].name}.json`);
  if (fs.existsSync(resFile)) {
    const res = JSON.parse(fs.readFileSync(resFile, 'utf8'));
    merged.modes.push({ mode: plan.modes[i].name, sites: res.sites });
    merged.failures.push(...res.failures.map(f => `${plan.modes[i].name}: ${f}`));
  } else {
    merged.failures.push(`${plan.modes[i].name}: no result file`);
  }
  fs.rmSync(dataDir, { recursive: true, force: true });
}

fs.writeFileSync(path.join(OUT_DIR, `${merged.name}-merged.json`), JSON.stringify(merged, null, 2));
console.log(`MODES-DONE modes=${merged.modes.length} failures=${merged.failures.length}`);
