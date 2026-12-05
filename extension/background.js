// Runs the C++ Trie engine (compiled to WebAssembly) and answers suggestion requests.
importScripts('engine.js');

const WORD_RE = /^[a-z]{5}$/;
const STATUS_RE = /^[gyb]{5}$/;

let enginePromise = null;
let ready = false;   // Trie currently built
let applied = [];    // [word, statuses] pairs already pruned into the Trie

function getEngine() {
  if (!enginePromise) {
    enginePromise = createEngine().then((m) => ({
      init: m.cwrap('wa_init', 'number', []),
      apply: m.cwrap('wa_apply', null, ['string', 'string']),
      best: m.cwrap('wa_best', 'string', []),
      free: m.cwrap('wa_free', null, []),
    }));
  }
  return enginePromise;
}

function isValidHistory(history) {
  return Array.isArray(history) && history.every((h) =>
    Array.isArray(h) && WORD_RE.test(h[0]) && STATUS_RE.test(h[1]));
}

async function suggest(history) {
  const e = await getEngine();
  // No awaits below: each request runs to completion before the next one starts.
  const extendsApplied = ready &&
    applied.length <= history.length &&
    applied.every((h, i) => h[0] === history[i][0] && h[1] === history[i][1]);

  if (!extendsApplied) {
    ready = e.init() === 1;
    applied = [];
    if (!ready) return '';
  }
  for (const [word, statuses] of history.slice(applied.length)) {
    e.apply(word, statuses);
  }
  applied = history.map((h) => [h[0], h[1]]);
  return e.best();
}

async function release() {
  const e = await getEngine();
  e.free();
  ready = false;
  applied = [];
}

chrome.runtime.onMessage.addListener((msg, _sender, sendResponse) => {
  if (msg?.type === 'suggest' && isValidHistory(msg.history)) {
    suggest(msg.history)
      .then((guess) => sendResponse({ guess }))
      .catch((err) => { console.error(err); sendResponse({ guess: '' }); });
    return true; // async response
  }
  if (msg?.type === 'free') {
    release().catch(console.error);
  }
  return false;
});
