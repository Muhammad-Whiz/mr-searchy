'use strict';
// ---------------------------------------------------------------------------
// Blackbox theme engine — sandbox-track port.
// Verbatim data mirror of chromium_integration/blackbox/ui/blackbox_theme_engine.cc
// (the machine source of truth). Palette hex values and glass params are
// copied 1:1 from the C++ presets; tools/verify/check_themes.py validates the
// C++ side and the browser track consumes the same numbers, so both tracks
// can never drift.
//
// 9 themes: Graphite Glass (signature dark, product default), Daylight
// (light), Midnight (dark, neutral) + 7 mood themes.
// 3 glass levels: opaque / subtle / clear — with the mechanical capability
// downgrade from ResolveGlassLevel() (no compositor => opaque; basic =>
// clear falls back to subtle).
// ---------------------------------------------------------------------------

const THEMES = {
  'graphite-glass': {
    name: 'Graphite Glass', dark: true,
    background: '#12151D', surface: '#1B1F27', surfaceElevated: '#232935',
    textPrimary: '#F2F4F8', textSecondary: '#A7AEBB',
    accent: '#3D7FFF', accentSecondary: '#8B5CFF',
    success: '#2EC48A', warning: '#FFB454', danger: '#FF5D5D',
    tabActiveBackground: '#2A3040', divider: '#2C3140',
  },
  'daylight': {
    name: 'Daylight', dark: false,
    background: '#F7F8FA', surface: '#FFFFFF', surfaceElevated: '#F0F2F6',
    textPrimary: '#202124', textSecondary: '#5F6368',
    accent: '#2B5FD9', accentSecondary: '#6B3FE4',
    success: '#189B6C', warning: '#B26A00', danger: '#C5221F',
    tabActiveBackground: '#FFFFFF', divider: '#E1E4EA',
  },
  'midnight': {
    name: 'Midnight', dark: true,
    background: '#0D0F12', surface: '#16181D', surfaceElevated: '#1E2128',
    textPrimary: '#ECEFF3', textSecondary: '#9AA2AE',
    accent: '#4C9AFF', accentSecondary: '#9A7BFF',
    success: '#2FC98E', warning: '#FFB454', danger: '#FF6B6B',
    tabActiveBackground: '#23262E', divider: '#262A33',
  },
  'nord-frost': {
    name: 'Nord Frost', dark: true,
    background: '#2E3440', surface: '#3B4252', surfaceElevated: '#434C5E',
    textPrimary: '#ECEFF4', textSecondary: '#D8DEE9',
    accent: '#88C0D0', accentSecondary: '#81A1C1',
    success: '#A3BE8C', warning: '#EBCB8B', danger: '#BF616A',
    tabActiveBackground: '#4C566A', divider: '#4C566A',
  },
  'sakura-bloom': {
    name: 'Sakura Bloom', dark: false,
    background: '#FFF5F7', surface: '#FFFFFF', surfaceElevated: '#FDECEF',
    textPrimary: '#3D2B33', textSecondary: '#7A5866',
    accent: '#C2185B', accentSecondary: '#7B3F98',
    success: '#2E7D51', warning: '#9A6A00', danger: '#B3261E',
    tabActiveBackground: '#FFFFFF', divider: '#F3D5DD',
  },
  'matcha-garden': {
    name: 'Matcha Garden', dark: false,
    background: '#F4F8F2', surface: '#FFFFFF', surfaceElevated: '#E8F1E4',
    textPrimary: '#24312A', textSecondary: '#5C6B60',
    accent: '#256B38', accentSecondary: '#1F6E6B',
    success: '#2E7D46', warning: '#8F6400', danger: '#B3261E',
    tabActiveBackground: '#FFFFFF', divider: '#D9E6D4',
  },
  'amber-dusk': {
    name: 'Amber Dusk', dark: true,
    background: '#1C1410', surface: '#261B14', surfaceElevated: '#322419',
    textPrimary: '#F7EFE6', textSecondary: '#C9B39D',
    accent: '#FF9F45', accentSecondary: '#FF6B8A',
    success: '#6FBF73', warning: '#FFD166', danger: '#FF6B6B',
    tabActiveBackground: '#3A2A1D', divider: '#3A2C1F',
  },
  'ocean-deep': {
    name: 'Ocean Deep', dark: true,
    background: '#0B1220', surface: '#101A2E', surfaceElevated: '#16233C',
    textPrimary: '#E6EEF9', textSecondary: '#8FA3BF',
    accent: '#2E9BFF', accentSecondary: '#4FD8C4',
    success: '#34C98F', warning: '#FFC864', danger: '#FF6B6B',
    tabActiveBackground: '#1A2A46', divider: '#1E2C48',
  },
  'solar-flare': {
    name: 'Solar Flare', dark: false,
    background: '#FFF8F0', surface: '#FFFFFF', surfaceElevated: '#FFF1E0',
    textPrimary: '#2B2118', textSecondary: '#6E5D4D',
    accent: '#B34A00', accentSecondary: '#9333EA',
    success: '#2E7D46', warning: '#9A6A00', danger: '#B3261E',
    tabActiveBackground: '#FFFFFF', divider: '#F2E2D2',
  },
};

const THEME_IDS = Object.keys(THEMES);
const GLASS_LEVELS = ['opaque', 'subtle', 'clear'];
const DEFAULTS = { theme: 'graphite-glass', glass: 'subtle' };

function lum(hex) {
  const n = parseInt(hex.slice(1), 16);
  const r = (n >> 16) & 255, g = (n >> 8) & 255, b = n & 255;
  return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}
function rgb(hex) {
  const n = parseInt(hex.slice(1), 16);
  return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
}

// BlackboxGlassParams — copied from ResolveGlassParams(): windowAlpha, surfaceAlpha,
// blur radius, scrim strength. Scrim direction: dark themes scrim toward
// black, light themes toward white (keeps text contrast on glass).
function glassParams(themeId, level) {
  const dark = THEMES[themeId].dark;
  switch (level) {
    case 'opaque': return { windowAlpha: 255, surfaceAlpha: 255, blur: 0, scrim: 0 };
    case 'subtle': return { windowAlpha: dark ? 235 : 238, surfaceAlpha: dark ? 216 : 222, blur: 24, scrim: dark ? 90 : 64 };
    case 'clear':  return { windowAlpha: dark ? 216 : 222, surfaceAlpha: dark ? 188 : 196, blur: 48, scrim: dark ? 128 : 96 };
    default:       return { windowAlpha: 255, surfaceAlpha: 255, blur: 0, scrim: 0 };
  }
}

// ScrimOver() from the C++ engine: mix the surface toward the scrim color.
function scrimOver(hex, scrimAlpha, darkSurface) {
  const scrim = darkSurface ? 0 : 255; // black scrim on dark surfaces, white on light
  const [r, g, b] = rgb(hex);
  const f = scrimAlpha / 255;
  const mix = c => Math.round(c * (1 - f) + scrim * f);
  return [mix(r), mix(g), mix(b)];
}

// ResolveGlassLevel(): mechanical capability downgrade, never cosmetic.
function resolveGlassLevel(requested, cap) {
  if (cap === 'none') return 'opaque';
  if (cap === 'basic' && requested === 'clear') return 'subtle';
  return requested;
}

// ResolveTheme(): full palette resolution for a (theme, level, capability) triple.
function resolve(themeId, level, cap) {
  if (!THEMES[themeId]) themeId = DEFAULTS.theme;
  if (!GLASS_LEVELS.includes(level)) level = DEFAULTS.glass;
  const lvl = resolveGlassLevel(level, cap || 'full');
  const t = THEMES[themeId];
  const p = glassParams(themeId, lvl);
  const darkSurface = lum(t.surface) < 128;
  const [sr, sg, sb] = scrimOver(t.surface, p.scrim, darkSurface);
  const [er, eg, eb] = scrimOver(t.surfaceElevated, p.scrim, darkSurface);
  const [tr, tg, tb] = scrimOver(t.tabActiveBackground, p.scrim, darkSurface);
  const [br, bgc, bb] = rgb(t.background);
  const tabAlpha = Math.min(p.surfaceAlpha + 16, 255);
  return {
    themeId, themeName: t.name, level: lvl, requestedLevel: level,
    dark: t.dark, blur: p.blur, cap: cap || 'full',
    bg: `rgba(${br},${bgc},${bb},${(p.windowAlpha / 255).toFixed(3)})`,
    surface: `rgba(${sr},${sg},${sb},${(p.surfaceAlpha / 255).toFixed(3)})`,
    surfaceSolid: t.surface,
    elevated: `rgba(${er},${eg},${eb},1)`,
    tabActive: `rgba(${tr},${tg},${tb},${(tabAlpha / 255).toFixed(3)})`,
  };
}

// The CSS custom-property block every surface consumes. Single resolution
// point — same contract as the C++ engine's ResolveTheme().
function cssText(resolved) {
  const t = THEMES[resolved.themeId];
  return `:root{
--blackbox-theme:'${t.name}';--blackbox-theme-id:'${resolved.themeId}';--blackbox-glass:'${resolved.level}';
--blackbox-dark:${resolved.dark ? 1 : 0};--blackbox-blur:${resolved.blur}px;
--blackbox-bg:${resolved.bg};--blackbox-bg-solid:${t.background};
--blackbox-surface:${resolved.surface};--blackbox-surface-solid:${resolved.surfaceSolid};
--blackbox-elevated:${resolved.elevated};--blackbox-tab-active:${resolved.tabActive};
--blackbox-text:${t.textPrimary};--blackbox-text-2:${t.textSecondary};
--blackbox-accent:${t.accent};--blackbox-accent-2:${t.accentSecondary};
--blackbox-success:${t.success};--blackbox-warning:${t.warning};--blackbox-danger:${t.danger};
--blackbox-divider:${t.divider};
--blackbox-radius-sm:8px;--blackbox-radius-md:12px;--blackbox-radius-lg:16px;
--blackbox-dur-fast:120ms;--blackbox-dur:180ms;--blackbox-dur-slow:240ms;--blackbox-ease:cubic-bezier(.2,.7,.3,1);
}`;
}

module.exports = { THEMES, THEME_IDS, GLASS_LEVELS, DEFAULTS, resolve, cssText, glassParams, resolveGlassLevel, lum };
