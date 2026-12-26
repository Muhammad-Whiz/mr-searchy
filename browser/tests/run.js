#!/usr/bin/env node
'use strict';
// ---------------------------------------------------------------------------
// Blackbox verification runner — one entry point for every gate.
//
//   node tests/run.js [--plans smoke,themes,realweb,lowband,perf] [--repeats N]
//
// What it does, in order:
//   1. Unit gates (node --test tests/unit) — pure logic, no display needed.
//   2. For each plan: launches the REAL browser once per (mode, repeat) with a
//      FRESH profile directory, so every cell starts cold and no cache can
//      leak across modes. Aggregates real measured timings into
//      test-results/<plan>-aggregated.json with median / p95 / min / max.
//
// Every number in the reports comes from these runs — nothing invented.
// ---------------------------------------------------------------------------
const { spawn, spawnSync } = require('child_process');
const fs = require('fs');
const path = require('path');

const BROWSER_DIR = path.join(__dirname, '..');
const PLANS_DIR = path.join(__dirname, 'plans');
const OUT_DIR = process.env.BB_TEST_OUT || path.join(BROWSER_DIR, 'test-results');
const DISPLAY = process.env.BB_TEST_DISPLAY || ':99';
const ELECTRON = path.join(BROWSER_DIR, 'node_modules', '.bin', 'electron');

function parseArgs() {
  const args = process.argv.slice(2);
  const get = (name, def) => {
    const i = args.indexOf('--' + name);
    return i >= 0 && args[i + 1] ? args[i + 1] : def;
  };
  return {
    plans: (get('plans', 'smoke') || 'smoke').split(',').map(s => s.trim()).filter(Boolean),
    repeats: Math.max(1, parseInt(get('repeats', '1'), 10) || 1),
  };
}

function runUnit() {
  console.log('== unit gates (node --test) ==');
  const files = fs.readdirSync(path.join(__dirname, 'unit')).filter(f => f.endsWith('.test.js'))
    .map(f => path.join(__dirname, 'unit', f));
  const r = spawnSync(process.execPath, ['--test', ...files], {
    stdio: 'inherit', encoding: 'utf8',
  });
  return r.status === 0;
}

function ensureXvfb() {
  if (process.env.BB_TEST_NO_XVFB === '1') return null;
  spawnSync('pkill', ['-f', 'Xvfb :99']);
  const xvfb = spawn('Xvfb', [DISPLAY, '-screen', '0', '1440x900x24', '-nolisten', 'tcp'], { stdio: 'ignore' });
  return xvfb;
}

// median / p95 / min / max over the collected real measurements
function agg(arr) {
  if (!arr || !arr.length) return null;
  const s = arr.slice().sort((a, b) => a - b);
  const q = p => s[Math.min(s.length - 1, Math.round(p * (s.length - 1)))];
  return { n: s.length, min: s[0], median: q(0.5), p95: q(0.95), max: s[s.length - 1] };
}

function runPlan(planName, repeats) {
  const planPath = path.join(PLANS_DIR, planName + '.json');
  const plan = JSON.parse(fs.readFileSync(planPath, 'utf8'));
  const name = plan.name || planName;
  const modes = plan.modes && plan.modes.length ? plan.modes : [{ name: 'default' }];
  const out = { name, planFile: path.basename(planPath), repeats, modes: [], failures: [] };

  for (let i = 0; i < modes.length; i++) {
    const cells = new Map();
    let netStats = null;
    for (let r = 0; r < repeats; r++) {
      const dataDir = `/tmp/blackbox-profile-${name}-${i}-${r}`;
      fs.rmSync(dataDir, { recursive: true, force: true });
      const env = {
        ...process.env,
        DISPLAY,
        BLACKBOX_GLASS_CAP: process.env.BLACKBOX_GLASS_CAP || 'none',
        BLACKBOX_DATA_DIR: dataDir,
        BB_TEST_PLAN: planPath,
        BB_TEST_MODE_INDEX: String(i),
      };
      const res = spawnSync(ELECTRON, ['.'], { env, stdio: 'pipe', timeout: 600000, maxBuffer: 32 * 1024 * 1024 });
      const log = (res.stdout || '').toString() + (res.stderr || '').toString();
      const line = log.split('\n').find(l => l.includes('HARNESS-DONE'));
      console.log(`[${name} mode=${modes[i].name} rep=${r + 1}/${repeats}] ${line || ('NO-HARNESS-LINE exit=' + res.status)}`);
      const resFile = path.join(OUT_DIR, `${name}-${modes[i].name}.json`);
      if (fs.existsSync(resFile)) {
        const rec = JSON.parse(fs.readFileSync(resFile, 'utf8'));
        out.failures.push(...rec.failures.map(f => `${modes[i].name}: ${f}`));
        if (rec.netStats && rec.netStats.length) netStats = rec.netStats[0];
        for (const s of rec.sites) {
          const c = cells.get(s.url) || { runs: 0, okRuns: 0, totalMs: [], loadEventMs: [], requests: [], shots: [] };
          c.runs++;
          if (s.ok) {
            c.okRuns++;
            c.totalMs.push(s.totalMs);
            if (s.timings) {
              c.loadEventMs.push(s.timings.loadEventMs || 0);
              c.requests.push(s.timings.requests || 0);
            }
          }
          if (s.shot) c.shots.push(s.shot);
          cells.set(s.url, c);
        }
      } else {
        out.failures.push(`${modes[i].name} rep=${r + 1}: no result file (exit=${res.status})`);
      }
      fs.rmSync(dataDir, { recursive: true, force: true });
    }
    const sites = [];
    for (const [url, c] of cells) {
      sites.push({
        url, runs: c.runs, okRuns: c.okRuns,
        totalMs: agg(c.totalMs), loadEventMs: agg(c.loadEventMs), requests: agg(c.requests),
        shots: [...new Set(c.shots)],
      });
    }
    out.modes.push({ mode: modes[i].name, netStats, sites });
  }
  fs.writeFileSync(path.join(OUT_DIR, `${name}-aggregated.json`), JSON.stringify(out, null, 2));
  return out;
}

function printSummary(results) {
  console.log('\n=== AGGREGATED RESULTS (median [min..max], from ' +
              results[0].repeats + ' cold run(s) per cell unless noted) ===');
  for (const r of results) {
    console.log(`\n# plan: ${r.name} (repeats=${r.repeats})`);
    for (const m of r.modes) {
      const blocked = m.netStats ? ` | lite-blocked=${m.netStats.blocked}` : '';
      console.log(`  mode: ${m.mode}${blocked}`);
      for (const s of m.sites) {
        const t = s.totalMs ? `${s.totalMs.median}ms [${s.totalMs.min}..${s.totalMs.max}] p95=${s.totalMs.p95}` : 'n/a';
        const req = s.requests ? ` req=${s.requests.median}` : '';
        console.log(`    ${s.url}  ${t}${req}  ok=${s.okRuns}/${s.runs}`);
      }
    }
  }
}

(async () => {
  const { plans, repeats } = parseArgs();
  const unitsOk = runUnit();
  const xvfb = ensureXvfb();
  await new Promise(r => setTimeout(r, 1200));
  const results = [];
  try {
    for (const p of plans) results.push(runPlan(p, repeats));
  } finally {
    if (xvfb) { try { xvfb.kill(); } catch (e) {} }
  }
  printSummary(results);
  const failures = results.reduce((n, r) => n + r.failures.length, 0);
  console.log(`\nRUNNER-DONE plans=${plans.length} repeats=${repeats} failures=${failures} units=${unitsOk ? 'PASS' : 'FAIL'}`);
  process.exit(failures === 0 && unitsOk ? 0 : 1);
})();
