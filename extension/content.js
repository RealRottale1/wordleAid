// Reads the NYT Wordle board and shows the engine's suggestion as placeholder letters.
(() => {
  const ROW_SEL = '[class*="Row-module_row"]';
  const TILE_SEL = '[class*="Tile-module_tile"]';
  const HINT_ATTR = 'data-wa-hint';
  const STATUS = { correct: 'g', present: 'y', absent: 'b' };

  let suggestion = '';    // best guess for the current history ('' = none)
  let requestedKey = null; // history the current suggestion belongs to
  let gameOver = false;
  let scheduled = false;

  function getRows() {
    return [...document.querySelectorAll(ROW_SEL)]
      .map((row) => [...row.querySelectorAll(TILE_SEL)])
      .filter((tiles) => tiles.length === 5);
  }

  const letterOf = (tile) => (tile.textContent || '').trim().toLowerCase();
  const stateOf = (tile) => tile.getAttribute('data-state');
  const isIdle = (tile) => {
    const a = tile.getAttribute('data-animation');
    return a === null || a === 'idle';
  };

  // 'evaluated' = all tiles revealed, 'revealing' = flip in progress, 'open' = not submitted.
  function rowState(tiles) {
    const evaluated = tiles.filter((t) => stateOf(t) in STATUS);
    if (evaluated.length === 5 && tiles.every(isIdle)) return 'evaluated';
    if (evaluated.length > 0) return 'revealing';
    return 'open';
  }

  function setHint(tile, value) {
    if (value) {
      if (tile.getAttribute(HINT_ATTR) !== value) tile.setAttribute(HINT_ATTR, value);
    } else if (tile.hasAttribute(HINT_ATTR)) {
      tile.removeAttribute(HINT_ATTR);
    }
  }

  function clearHints(rows, except = null) {
    for (const tiles of rows) {
      if (tiles !== except) tiles.forEach((t) => setHint(t, ''));
    }
  }

  function render(rows, activeRow) {
    clearHints(rows, activeRow);
    // Hide everything if any typed letter differs from the suggestion; reshow once it matches again.
    const mismatch = activeRow.some((t, i) =>
      stateOf(t) === 'tbd' && letterOf(t) !== suggestion[i]);
    activeRow.forEach((t, i) => setHint(t, suggestion && !mismatch ? suggestion[i] : ''));
  }

  function requestSuggestion(history, key) {
    chrome.runtime.sendMessage({ type: 'suggest', history }, (resp) => {
      if (chrome.runtime.lastError || key !== requestedKey) return;
      suggestion = resp?.guess || '';
      schedule();
    });
  }

  function endGame(rows) {
    clearHints(rows);
    if (gameOver) return;
    gameOver = true;
    suggestion = '';
    requestedKey = null;
    chrome.runtime.sendMessage({ type: 'free' });
  }

  function scan() {
    scheduled = false;
    const rows = getRows();
    if (rows.length === 0) return; // board not shown yet

    const history = [];
    let activeRow = null;
    let revealing = false;
    for (const tiles of rows) {
      const state = rowState(tiles);
      if (state === 'evaluated') {
        history.push([
          tiles.map(letterOf).join(''),
          tiles.map((t) => STATUS[stateOf(t)]).join(''),
        ]);
        continue;
      }
      revealing = state === 'revealing';
      activeRow = tiles;
      break;
    }

    const won = history.some((h) => h[1] === 'ggggg');
    if (won || !activeRow) {
      endGame(rows);
      return;
    }
    gameOver = false;

    if (revealing) {
      clearHints(rows);
      return;
    }

    const key = JSON.stringify(history);
    if (key !== requestedKey) {
      requestedKey = key;
      suggestion = '';
      clearHints(rows);
      requestSuggestion(history, key);
      return;
    }
    render(rows, activeRow);
  }

  function schedule() {
    if (scheduled) return;
    scheduled = true;
    setTimeout(scan, 50);
  }

  new MutationObserver(schedule).observe(document.body, {
    subtree: true,
    childList: true,
    characterData: true,
    attributes: true,
    attributeFilter: ['data-state', 'data-animation'],
  });
  schedule();
})();
