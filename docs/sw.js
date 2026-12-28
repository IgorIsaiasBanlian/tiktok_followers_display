/* Autoria: Igor Isaias Banlian, com a ajuda do Claude Sonnet 5.5 e do Claude Opus 5.6 (Anthropic). SPDX-License-Identifier: GPL-3.0-only */
// Guarda a página para abrir mesmo sem internet (a conversa com a placa é por Bluetooth e não precisa de rede).
const CACHE = 'tkdisp-v10';   // trocar o número descarta a cópia antiga guardada nos aparelhos
self.addEventListener('install', e => { e.waitUntil(caches.open(CACHE).then(c => c.addAll(['./', './index.html'])).then(() => self.skipWaiting())); });
self.addEventListener('activate', e => { e.waitUntil(caches.keys().then(ks => Promise.all(ks.filter(k => k !== CACHE).map(k => caches.delete(k)))).then(() => self.clients.claim())); });
self.addEventListener('fetch', e => {
  if (e.request.method !== 'GET' || new URL(e.request.url).origin !== location.origin) return;
  e.respondWith(fetch(e.request).then(r => { if (r.ok) { const c = r.clone(); caches.open(CACHE).then(x => x.put(e.request, c)); } return r; }).catch(() => caches.match(e.request)));   // só guarda respostas boas (r.ok): uma página de erro não pode substituir a cópia
});
