'use strict';
// Chrome UI preload — the only bridge between our chrome renderer and main.
// Everything is explicit, allow-listed, context-isolated.
const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('ms', {
  getState: () => ipcRenderer.invoke('ms:get-state'),
  newTab: url => ipcRenderer.invoke('ms:tab-new', url),
  closeTab: id => ipcRenderer.invoke('ms:tab-close', id),
  activate: id => ipcRenderer.invoke('ms:tab-activate', id),
  navigate: (id, url) => ipcRenderer.invoke('ms:navigate', { id, url }),
  nav: (id, dir) => ipcRenderer.invoke('ms:nav', { id, dir }),
  reload: id => ipcRenderer.invoke('ms:reload', id),
  stop: id => ipcRenderer.invoke('ms:stop', id),
  zoom: (id, delta) => ipcRenderer.invoke('ms:zoom', { id, delta }),
  suggest: q => ipcRenderer.invoke('ms:omnibox-suggest', q),
  setSettings: patch => ipcRenderer.invoke('ms:settings-set', patch),
  toggleBookmark: (url, title) => ipcRenderer.invoke('ms:bookmark-toggle', { url, title }),
  isBookmarked: url => ipcRenderer.invoke('ms:bookmark-is', url),
  openDownload: p => ipcRenderer.invoke('ms:downloads-open', p),
  openExternal: url => ipcRenderer.invoke('ms:open-external', url),
  window: action => ipcRenderer.invoke('ms:window', action),
  devtools: id => ipcRenderer.invoke('ms:devtools', id),
  checkUpdates: () => ipcRenderer.invoke('ms:updates-check'),
  onTokens: cb => ipcRenderer.on('ms:tokens', (e, css) => cb(css)),
  onEvent: cb => ipcRenderer.on('ms:event', (e, payload) => cb(payload)),
});
