#pragma once

#include <Arduino.h>

// Generated from morse-playground.html by test/generate-morse-page.js.
static const char MORSE_PLAYGROUND_PAGE[] PROGMEM = R"AREDN_MORSE(<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#173b33">
  <title>Morse Playground</title>
  <style>
    :root { color-scheme: light; font-family: "Trebuchet MS", "Segoe UI", sans-serif; color: #172722; background: #f3f5ef; }
    * { box-sizing: border-box; }
    body { min-width: 320px; margin: 0; background-image: radial-gradient(#cbd5cc 0.65px, transparent 0.65px); background-size: 16px 16px; }
    header { padding: 32px 20px; color: #f6f7f2; background: #173b33; border-bottom: 5px solid #c55b36; }
    .wrap { width: min(900px, 100%); margin: 0 auto; }
    .header-label, .experimental-note { display: none; }
    .controller-page .header-label, .controller-page .experimental-note { display: block; }
    .header-label { margin: 0 0 7px; color: #c8d9ce; font-size: .76rem; font-weight: 700; letter-spacing: .08em; text-transform: uppercase; }
    .standalone-header { display: block; text-transform: none; }
    .controller-page .standalone-header { display: none; }
    .header-label-link { color: inherit; text-decoration: none; }
    .header-label-link:hover, .header-label-link:focus-visible { text-decoration: underline; text-underline-offset: 3px; }
    .header-label-link:focus-visible { outline: 2px solid #e2a34c; outline-offset: 3px; }
    h1 { margin: 0; font-size: clamp(1.9rem, 7vw, 2.7rem); }
    header .subtitle { margin: 10px 0 0; color: #d8e3dc; line-height: 1.5; }
    header .experimental-note { margin: 8px 0 0; color: #e2a34c; font-size: .72rem; line-height: 1.35; }
    .experimental-note a { color: inherit; }
    main { padding: 28px 20px; }
    .panel { margin-bottom: 20px; padding: 22px; border: 1px solid #d7ded7; border-radius: 14px; background: #fff; box-shadow: 0 8px 24px rgb(23 39 34 / 7%); }
    h2, .reference summary { margin: 0; padding-left: 12px; border-left: 4px solid #c55b36; color: #173b33; font-size: 1.5rem; line-height: 1.2; }
    h3 { margin: 0 0 8px; color: #173b33; font-size: 1.05rem; }
    p { line-height: 1.5; }
    .intro, .hint { color: #5c6e66; }
    .intro { margin: 8px 0 16px; }
    .hint { margin: 8px 0; font-size: .9rem; }
    label { display: block; font-weight: 700; }
    label[for="message"] { margin-bottom: 8px; }
    textarea, input[type="text"], select { width: 100%; padding: 10px; border: 1px solid #aebdb3; border-radius: 6px; font: inherit; }
    .message-input { position: relative; }
    .message-input textarea, .message-highlight { width: 100%; min-height: 95px; padding: 10px; font: inherit; line-height: normal; white-space: pre-wrap; overflow-wrap: break-word; scrollbar-gutter: stable; }
    .message-input textarea { position: relative; display: block; resize: vertical; }
    .message-highlight { position: absolute; inset: 0; overflow: auto; border: 1px solid transparent; pointer-events: none; }
    .message-input.playing textarea { color: transparent; background: transparent; caret-color: #172722; }
    input[type="text"] { min-height: 44px; }
    textarea:focus-visible, input:focus-visible, select:focus-visible, button:focus-visible, summary:focus-visible { outline: 3px solid #c55b36; outline-offset: 2px; }
    .morse { min-height: 52px; margin: 8px 0 16px; padding: 12px; border-radius: 7px; background: #f3f7f3; overflow-wrap: anywhere; white-space: pre-wrap; }
    .message-code { margin: 8px 0 16px; }
    .code-size { display: flex; justify-content: flex-end; align-items: center; gap: 8px; margin-top: 8px; }
    .code-size button { width: 44px; padding: 9px; }
    .code-size span { min-width: 3.5em; text-align: center; }
    .encoded-wrap { position: relative; margin: 8px 0 16px; }
    .encoded-output { min-height: 60px; margin: 0; padding-right: 64px; font-size: var(--morse-size, 100%); }
    .copy-code { position: absolute; top: 8px; right: 8px; display: inline-flex; align-items: center; justify-content: center; width: 44px; padding: 9px; }
    .copy-code svg { width: 18px; height: 18px; }
    .copy-dialog { max-width: min(420px, calc(100% - 32px)); padding: 22px; border: 1px solid #d7ded7; border-radius: 14px; color: #172722; background: #fff; box-shadow: 0 8px 24px rgb(23 39 34 / 20%); }
    .copy-dialog::backdrop { background: rgb(23 39 34 / 45%); }
    .copy-dialog .error { color: #a2382d; }
    .morse-symbols { font: 700 1.4rem/1.5 monospace; letter-spacing: .25em; }
    .encoded-output .morse-symbols { font-size: 1.4em; }
    .morse-word { display: inline-block; max-width: 100%; margin: 0 .6em .35em 0; padding: .2em .4em; border: 1px solid #aebdb3; border-radius: 8px; background: #e4eee8; vertical-align: middle; }
    .morse-letter { display: inline-block; padding: 0 .25em; border-radius: 5px; background: #fff1d2; color: #593e11; }
    .morse-pattern { display: inline-block; padding: 0 .25em; border-radius: 5px; background: #fff1d2; color: #593e11; font-size: 1.2rem; letter-spacing: .2em; white-space: nowrap; vertical-align: middle; }
    #last-result:not(.error) .morse-pattern { background: #26d143; color: #315b3c; }
    #last-result.error .morse-pattern { background: #ff9c75; color: #823d31; }
    .controls, .buttons, .options { display: flex; flex-wrap: wrap; align-items: center; gap: 10px 16px; }
    .controls { margin: 16px 0; }
    .controls label, .options label { display: inline-flex; gap: 8px; align-items: center; }
    .options select { width: auto; }
    input[type="range"] { width: min(220px, 50vw); accent-color: #173b33; }
    input[type="checkbox"] { width: 20px; height: 20px; accent-color: #173b33; }
    button { min-height: 44px; padding: 9px 16px; border: 0; border-radius: 6px; background: #173b33; color: white; font: inherit; font-weight: 700; cursor: pointer; }
    button:hover { background: #245447; }
    button.secondary { color: #173b33; background: #e4eee8; }
    button.secondary:hover { background: #d4e4da; }
    button:disabled { opacity: .5; cursor: not-allowed; }
    .light-control { display: flex; align-items: center; gap: 14px; margin: 16px 0; }
    .light-control label { display: inline-flex; align-items: center; gap: 8px; }
    .pattern-control { display: flex; flex-wrap: wrap; align-items: center; gap: 0 8px; margin: 16px 0; }
    .pattern-control label { display: inline-flex; align-items: center; gap: 8px; white-space: nowrap; }
    .lamp { flex: 0 0 64px; width: 64px; height: 64px; border: 4px solid #aebdb3; border-radius: 50%; background: #263d36; }
    .lamp.on { border-color: #e2a34c; background: #ffe19a; box-shadow: 0 0 18px #e2a34c; }
    .status { min-height: 1.5em; margin: 10px 0 0; color: #435d51; }
    .status.error { color: #a2382d; }
    .sr-only { position: absolute; width: 1px; height: 1px; padding: 0; margin: -1px; overflow: hidden; clip: rect(0, 0, 0, 0); white-space: nowrap; border: 0; }
    .practice-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(100%, 290px), 1fr)); gap: 18px; }
    .exercise { padding: 18px; border: 1px solid #d7ded7; border-radius: 10px; }
    .exercise input[type="text"] { margin: 8px 0 12px; }
    .listen-keyboard { display: none; margin: 12px 0; }
    .listen-keyboard-row { display: flex; justify-content: center; gap: 4px; margin: 4px 0; }
    .listen-keyboard button { flex: 1 1 0; min-width: 0; min-height: 46px; padding: 6px 1px; font-size: 1rem; }
    #listen-group, #practice-group, #key-mode, #timing-mode { margin: 8px 0 16px; }
    .target { margin: 12px 0; font-size: 1.15rem; }
    .target strong { font-size: 1.8rem; color: #173b33; }
    .auto-speed { display: block; margin-top: 8px; color: #173b33; font-size: 1.1rem; }
    .symbol-buttons button { flex: 1 1 100px; min-height: 60px; font-size: 1.15rem; }
    .symbol-buttons button { touch-action: none; user-select: none; }
    .symbol-buttons button.pressed { background: #c55b36; }
    .current-character { color: #172722; background: #ffe19a; border-radius: 3px; }
    .current-symbol { color: #fff; background: #a2382d; border-radius: 3px; }
    [hidden] { display: none !important; }
    details summary { color: #173b33; cursor: pointer; font-weight: 700; list-style-position: inside; }
    .table { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(100%, 185px), 1fr)); gap: 6px; margin-top: 16px; }
    .table button { display: flex; justify-content: space-between; gap: 10px; padding: 8px; border-radius: 6px; background: #f3f7f3; color: #172722; text-align: left; }
    .table button:hover { background: #e4eee8; }
    .table button.reference-playing { background: #ffe19a; }
    @media (max-width: 380px) {
      .pattern-control label { font-size: .9rem; }
      .pattern-control { column-gap: 4px; }
      #listen-pattern { font-size: 1rem; letter-spacing: .12em; }
      .listen-keyboard-row { gap: 2px; }
      .listen-keyboard button { min-height: 42px; font-size: .9rem; }
    }
    @media (max-width: 600px) { .listen-keyboard { display: block; } }
    @media (prefers-reduced-motion: reduce) { *, *::before, *::after { scroll-behavior: auto !important; } }
  </style>
  <script data-page-context>
    if (['http:', 'https:'].includes(window.location.protocol) &&
        window.location.pathname === '/morse-playground') {
      document.documentElement.classList.add('controller-page');
    }
  </script>
</head>
<body>
  <header>
    <div class="wrap">
      <p id="portal-header" class="header-label"><a class="header-label-link" href="/" title="Open the AREDN services portal">AREDN · Local services</a></p>
      <p class="header-label standalone-header"><a class="header-label-link" href="https://bitfabrik.io/tools.html">Tools | bitfabrik.io</a></p>
      <h1>Morse Playground</h1>
      <p class="subtitle">Listen, practice, and learn Morse code. No radio or internet connection required.</p>
      <p class="experimental-note">EXPERIMENTAL ESP32 WEB SERVICE · <a href="https://github.com/jurgen178/aredn-services" target="_blank" rel="noopener noreferrer">Project on GitHub</a></p>
    </div>
  </header>
  <main class="wrap">
    <section class="panel" aria-labelledby="settings-title">
      <h2 id="settings-title">Settings</h2>
      <div class="controls">
        <label for="wpm">Speed: <output id="speed">15</output> WPM</label>
        <input id="wpm" type="range" min="5" max="30" value="15">
      </div>
      <div class="options">
        <label><input id="sound" type="checkbox" checked> Sound</label>
      </div>
      <p id="settings-storage-status" class="hint" role="status" hidden></p>
    </section>

    <section class="panel" aria-labelledby="send-title">
      <h2 id="send-title">Send a message</h2>
      <p class="intro">Type a message, then listen or watch the signal.</p>
      <label for="message">Your message</label>
      <div id="message-input" class="message-input">
        <div id="message-highlight" class="message-highlight" aria-hidden="true" hidden></div>
        <textarea id="message" maxlength="1000" spellcheck="false">CQ CQ DE AREDN</textarea>
      </div>
      <p class="hint">Letters A–Z, numbers and common punctuation.</p>
      <details id="message-code" class="message-code" open>
        <summary>Morse code</summary>
        <div class="code-size" role="group" aria-label="Morse code size">
          <button id="code-smaller" class="secondary" type="button" aria-label="Decrease Morse code size">−</button>
          <span><output id="code-size">100</output>%</span>
          <button id="code-larger" class="secondary" type="button" aria-label="Increase Morse code size">+</button>
        </div>
        <div class="encoded-wrap">
          <div id="encoded" class="morse encoded-output" aria-label="Morse code"></div>
          <button id="copy-code" class="secondary copy-code" type="button" aria-label="Copy Morse code as text and image" title="Copy Morse code as text and image">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="9" y="9" width="11" height="11" rx="2"></rect><path d="M15 9V6a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v7a2 2 0 0 0 2 2h3"></path></svg>
          </button>
        </div>
      </details>
      <dialog id="copy-dialog" class="copy-dialog" aria-labelledby="copy-dialog-title" aria-describedby="copy-dialog-message">
        <h3 id="copy-dialog-title"></h3>
        <p id="copy-dialog-message"></p>
        <form method="dialog"><button type="submit" autofocus>OK</button></form>
      </dialog>
      <div class="options">
        <label><input id="longer-pauses" type="checkbox"> Longer pauses between letters and words</label>
        <label for="pause-factor">Pause length
          <select id="pause-factor" disabled>
            <option value="2">2×</option>
            <option value="3" selected>3×</option>
            <option value="4">4×</option>
            <option value="5">5×</option>
            <option value="6">6×</option>
            <option value="7">7×</option>
            <option value="8">8×</option>
            <option value="9">9×</option>
            <option value="10">10×</option>
          </select>
        </label>
      </div>
      <p class="hint">Keeps dots and dashes at the selected speed. Changes apply when you send a message.</p>
      <div class="buttons">
        <button id="play" type="button">Send message</button>
        <button id="pause" type="button" class="secondary" disabled>Pause</button>
      </div>
      <div class="light-control">
        <div id="send-lamp" class="lamp" aria-hidden="true"></div>
        <label><input id="send-light" type="checkbox" role="switch" checked> Light</label>
      </div>
      <p id="play-status" class="status" role="status" aria-live="polite"></p>
    </section>

    <section class="panel" aria-labelledby="practice-title">
      <h2 id="practice-title">Practice</h2>
      <p class="intro">Start with individual letters and numbers.</p>
      <div class="practice-grid">
        <section class="exercise" aria-labelledby="listen-title">
          <h3 id="listen-title">Listen and recognize</h3>
          <p class="hint">On a phone, tap the matching key below. On desktop, press its key.</p>
          <label for="listen-group">Characters</label>
          <select id="listen-group">
            <option value="starter">Getting started: E T A N I M</option>
            <option value="letters" selected>Letters A–Z</option>
            <option value="numbers">Numbers 0–9</option>
            <option value="all">Letters and numbers</option>
          </select>
          <div class="buttons">
            <button id="listen-new" type="button">New character</button>
            <button id="listen-repeat" type="button" class="secondary" disabled>Repeat</button>
            <button id="listen-stop" type="button" class="secondary" disabled>Stop</button>
          </div>
          <div id="listen-keyboard" class="listen-keyboard" role="group" aria-label="Character keyboard"></div>
          <div class="light-control">
            <div id="listen-lamp" class="lamp" aria-hidden="true"></div>
            <label><input id="listen-light" type="checkbox" role="switch" checked> Light</label>
          </div>
          <div class="pattern-control">
            <label><input id="show-pattern" type="checkbox"> Show pattern</label>
            <code id="listen-pattern" class="morse-symbols morse-pattern" hidden></code>
          </div>
          <p id="guess-status" class="status" role="status" aria-live="polite">Click "New character" to begin.</p>
          <p id="listen-countdown" class="hint" role="status" aria-live="polite" hidden>
            <span id="listen-countdown-text" aria-hidden="true"></span>
            <span class="sr-only">Next character starts automatically in four seconds.</span>
          </p>
        </section>
        <section class="exercise" aria-labelledby="key-title">
          <h3 id="key-title">Send a character</h3>
          <label for="practice-group">Characters</label>
          <select id="practice-group">
            <option value="starter">Getting started: E T A N I M</option>
            <option value="letters" selected>Letters A–Z</option>
            <option value="numbers">Numbers 0–9</option>
            <option value="all">Letters and numbers</option>
          </select>
          <label for="key-mode">Key type</label>
          <select id="key-mode">
            <option value="straight">Straight key</option>
            <option value="paddle">Paddle keyer (Iambic A)</option>
          </select>
          <div id="timing-control">
            <label for="timing-mode">Timing</label>
            <select id="timing-mode">
              <option value="fixed">Fixed WPM</option>
              <option value="auto" selected>Auto</option>
            </select>
            <output id="auto-speed" class="auto-speed" hidden></output>
          </div>
          <p id="straight-help" class="hint">Press briefly for a dot; hold longer for a dash. In Auto mode, send the shown R with its dash about three times as long as each dot. Use the button or the Space key. <span id="straight-timing"></span></p>
          <p id="paddle-help" class="hint" hidden>Hold Dot or Dash to repeat; hold both to alternate. Use the key immediately left of X and X (Y/X on German keyboards, Z/X on English keyboards), or touch. With a mouse, left-click a paddle; right-click sends the other side.</p>
          <p class="hint">Pause briefly after each character. Your result and the next character appear automatically.</p>
          <p class="target">Send: <strong id="target"></strong> <span id="calibration-pattern" class="morse-symbols morse-pattern" hidden>·—·</span></p>
          <div id="key-surface" class="buttons symbol-buttons">
            <button id="straight" type="button">Press for dot or dash</button>
            <button id="dot" type="button" hidden>Dot · (left of X)</button>
            <button id="dash" type="button" hidden>Dash — (X)</button>
          </div>
          <div class="light-control">
            <div id="key-lamp" class="lamp" aria-hidden="true"></div>
            <label><input id="key-light" type="checkbox" role="switch" checked> Light</label>
          </div>
          <div id="key-code" class="morse" aria-label="Your keyed Morse code">No signals yet</div>
          <p id="last-result" class="status" role="status" aria-live="polite"></p>
          <p id="key-status" class="status" role="status" aria-live="polite"></p>
        </section>
      </div>
    </section>

    <section class="panel">
      <details class="reference">
        <summary>Morse code reference</summary>
        <p class="hint">International Morse code. A dot is one time unit, a dash is three. Select a character to play its pattern.</p>
        <div id="reference" class="table"></div>
        <p id="reference-status" class="status" role="status" aria-live="polite"></p>
      </details>
    </section>
  </main>
  <script>
    'use strict';
    const MORSE = {
      A: '.-', B: '-...', C: '-.-.', D: '-..', E: '.', F: '..-.', G: '--.', H: '....', I: '..',
      J: '.---', K: '-.-', L: '.-..', M: '--', N: '-.', O: '---', P: '.--.', Q: '--.-',
      R: '.-.', S: '...', T: '-', U: '..-', V: '...-', W: '.--', X: '-..-', Y: '-.--', Z: '--..',
      0: '-----', 1: '.----', 2: '..---', 3: '...--', 4: '....-', 5: '.....', 6: '-....',
      7: '--...', 8: '---..', 9: '----.', '.': '.-.-.-', ',': '--..--', '?': '..--..',
      "'": '.----.', '!': '-.-.--', '/': '-..-.', '(': '-.--.', ')': '-.--.-',
      '&': '.-...', ':': '---...', ';': '-.-.-.', '=': '-...-', '+': '.-.-.',
      '-': '-....-', '_': '..--.-', '"': '.-..-.', '$': '...-..-', '@': '.--.-.'
    };
    const practiceCharacters = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789';
    const practiceGroups = {
      starter: 'ETANIM', letters: 'ABCDEFGHIJKLMNOPQRSTUVWXYZ', numbers: '0123456789', all: practiceCharacters
    };
    const $ = id => document.getElementById(id);
    let audioContext = null;
    let playback = null;
    let playbackVersion = 0;
    let listeningCharacter = '';
    let listeningFailures = 0;
    let listeningAdvanceTimer = null;
    let listeningLocked = false;
    let listeningKeyButtons = [];
    let targetCharacter = '';
    let keyed = '';
    let attemptTimer = null;
    let attemptDeadline = null;
    let inputVersion = 0;
    let straightStarted = null;
    let straightTone = null;
    let autoUnit = null;
    let autoDashRatio = null;
    let autoThresholdFactor = null;
    let autoSamples = [];
    let autoDurations = [];
    let autoAmbiguousFailures = 0;
    let calibrationRetryTarget = null;
    let interSymbolGap = null;
    let lastSignalEnd = null;
    const straightSources = new Set();
    const paddles = { dot: new Set(), dash: new Set() };
    const pointerSides = new Map();
    const mouseSides = new Map();
    let paddleState = null;
    let paddleTimer = null;

    function encode(text) {
      const words = text.toUpperCase().trim().split(/\s+/).filter(Boolean);
      const unsupported = [...new Set(words.join('').split('').filter(char => !MORSE[char]))];
      return { code: words.map(word => [...word].map(char => MORSE[char] || '?').join(' ')).join(' / '), unsupported };
    }

    function displayMorse(code) {
      return code.replace(/\./g, '·').replace(/-/g, '—');
    }

    function morseSpan(code, isPattern = false) {
      const span = document.createElement('span');
      span.className = isPattern ? 'morse-symbols morse-pattern' : 'morse-symbols';
      span.textContent = displayMorse(code);
      return span;
    }

    function makeTimeline(text, wpm, spacing = 1) {
      const words = text.toUpperCase().trim().split(/\s+/).filter(Boolean);
      const unit = 1.2 / wpm;
      const events = [];
      let time = 0;
      let characterIndex = 0;
      words.forEach((word, wordIndex) => {
        if (wordIndex) time += 7 * unit * spacing;
        [...word].forEach((char, charIndex) => {
          if (charIndex) time += 3 * unit * spacing;
          [...MORSE[char]].forEach((symbol, symbolIndex) => {
            if (symbolIndex) time += unit;
            const duration = (symbol === '.' ? 1 : 3) * unit;
            events.push({ start: time, duration, characterIndex, symbolIndex, symbol });
            time += duration;
          });
          characterIndex++;
        });
      });
      return { events, duration: time };
    }

    function setStatus(id, text, error = false) {
      $(id).textContent = text;
      $(id).classList.toggle('error', error);
    }

    function setMorseStatus(id, parts, error = false) {
      $(id).replaceChildren(...parts.map(part => typeof part === 'string' ? part : morseSpan(part.code, true)));
      $(id).classList.toggle('error', error);
    }

    const savedSettings = {
      wpm: { valid: value => /^(?:[5-9]|[12][0-9]|30)$/.test(value) },
      sound: { checkbox: true },
      'longer-pauses': { checkbox: true },
      'pause-factor': { values: ['2', '3', '4', '5', '6', '7', '8', '9', '10'] },
      'message-code': { booleanProperty: 'open' },
      'code-size': { valid: value => /^(?:[5-9]0|1[0-5]0)$/.test(value) },
      'send-light': { checkbox: true },
      'listen-light': { checkbox: true },
      'show-pattern': { checkbox: true },
      'listen-group': { values: ['starter', 'letters', 'numbers', 'all'] },
      'key-light': { checkbox: true },
      'practice-group': { values: ['starter', 'letters', 'numbers', 'all'] },
      'key-mode': { values: ['straight', 'paddle'] },
      'timing-mode': { key: 'timing', values: ['fixed', 'auto'] }
    };
    const invalidSettings = new Set();
    const unsavedSettings = new Set();
    let settingsReadFailed = false;

    function updateStorageStatus() {
      const status = $('settings-storage-status');
      status.textContent = settingsReadFailed || unsavedSettings.size
        ? 'Settings cannot be loaded or saved in this browser.'
        : invalidSettings.size ? 'Some saved settings are invalid and were not applied.' : '';
      status.hidden = !status.textContent;
    }

    function settingsStorageError(error) {
      if (!['SecurityError', 'QuotaExceededError', 'NotAllowedError'].includes(error.name)) throw error;
    }

    function loadSettings() {
      try {
        for (const [id, setting] of Object.entries(savedSettings)) {
          const value = window.localStorage.getItem(`morse-playground-${setting.key || id}`);
          if (value === null) continue;
          const booleanProperty = setting.checkbox ? 'checked' : setting.booleanProperty;
          const valid = booleanProperty ? value === 'true' || value === 'false'
            : setting.values ? setting.values.includes(value) : setting.valid(value);
          if (!valid) { invalidSettings.add(id); continue; }
          if (booleanProperty) $(id)[booleanProperty] = value === 'true';
          else $(id).value = value;
        }
      } catch (error) {
        settingsStorageError(error);
        settingsReadFailed = true;
      }
      updateStorageStatus();
    }

    function saveSetting(id) {
      const setting = savedSettings[id];
      try {
        const booleanProperty = setting.checkbox ? 'checked' : setting.booleanProperty;
        const value = booleanProperty ? String($(id)[booleanProperty]) : $(id).value;
        window.localStorage.setItem(`morse-playground-${setting.key || id}`, value);
        invalidSettings.delete(id);
        unsavedSettings.delete(id);
      } catch (error) {
        settingsStorageError(error);
        unsavedSettings.add(id);
      }
      updateStorageStatus();
    }

    function makeCodeWords(code) {
      return code.split(' / ').map(wordCode => {
        const word = document.createElement('span');
        word.className = 'morse-word';
        wordCode.split(' ').forEach((letterCode, letterIndex) => {
          if (letterIndex) word.append('   ');
          const letter = morseSpan(letterCode);
          letter.classList.add('morse-letter');
          word.append(letter);
        });
        return word;
      });
    }

    function updateMessage() {
      if (playback && playback.feedbackId === 'play-status') stopPlayback('Stopped.');
      const result = encode($('message').value);
      if (result.code) {
        $('encoded').replaceChildren(...makeCodeWords(result.code));
      } else {
        $('encoded').textContent = 'Your Morse code appears here.';
      }
      setStatus('play-status', result.unsupported.length ? `Unsupported characters: ${result.unsupported.join(' ')}` : '', result.unsupported.length > 0);
    }

    function updateCodeSize() {
      const size = Number($('code-size').value);
      $('encoded').style.setProperty('--morse-size', `${size}%`);
      $('code-smaller').disabled = size <= 50;
      $('code-larger').disabled = size >= 150;
    }

    function showCopyDialog(message, error = false) {
      $('copy-dialog-title').textContent = error ? 'Copy failed' : 'Copied';
      $('copy-dialog-title').classList.toggle('error', error);
      $('copy-dialog-message').textContent = message;
      $('copy-dialog').showModal();
    }

    function codeImage(code) {
      const preview = document.createElement('div');
      preview.className = 'morse encoded-output';
      preview.style.cssText = `position: fixed; left: -10000px; top: 0; width: ${$('message-code').clientWidth}px; margin: 0;`;
      preview.style.setProperty('--morse-size', `${$('code-size').value}%`);
      preview.append(...makeCodeWords(code));
      document.body.append(preview);
      try {
        const bounds = preview.getBoundingClientRect();
        const scale = Math.min(window.devicePixelRatio || 1, 2);
        const canvas = document.createElement('canvas');
        canvas.width = Math.ceil(bounds.width * scale);
        canvas.height = Math.ceil(bounds.height * scale);
        const context = canvas.getContext('2d');
        if (!context || !canvas.width || !canvas.height) throw new Error('Image rendering is unavailable');
        context.scale(scale, scale);
        function box(element) {
          const rect = element.getBoundingClientRect();
          const style = getComputedStyle(element);
          const x = rect.left - bounds.left, y = rect.top - bounds.top;
          const radius = Math.min(parseFloat(style.borderRadius) || 0, rect.width / 2, rect.height / 2);
          context.beginPath();
          context.roundRect(x, y, rect.width, rect.height, radius);
          context.fillStyle = style.backgroundColor;
          context.fill();
          if (parseFloat(style.borderTopWidth)) {
            context.strokeStyle = style.borderTopColor;
            context.lineWidth = parseFloat(style.borderTopWidth);
            context.stroke();
          }
          return { rect, style, x, y };
        }
        box(preview);
        for (const word of preview.children) {
          box(word);
          for (const letter of word.children) {
            const { rect, style, x, y } = box(letter);
            context.font = `${style.fontWeight} ${style.fontSize} ${style.fontFamily}`;
            context.fillStyle = style.color;
            context.textBaseline = 'middle';
            let textX = x + parseFloat(style.paddingLeft);
            const spacing = parseFloat(style.letterSpacing) || 0;
            for (const symbol of letter.textContent) {
              context.fillText(symbol, textX, y + rect.height / 2);
              textX += context.measureText(symbol).width + spacing;
            }
          }
        }
        return new Promise((resolve, reject) => canvas.toBlob(blob => {
          if (blob) resolve(blob);
          else reject(new Error('Could not create the image'));
        }, 'image/png'));
      } finally {
        preview.remove();
      }
    }

    async function copyCode() {
      const message = $('message').value;
      const result = encode(message);
      if (!result.code) { showCopyDialog('Enter a message first.', true); return; }
      if (result.unsupported.length) {
        showCopyDialog(`Unsupported characters: ${result.unsupported.join(' ')}`, true);
        return;
      }
      if (!navigator.clipboard || !navigator.clipboard.write || !window.ClipboardItem) {
        showCopyDialog('Copying text and images requires a supported browser and a secure context (HTTPS, localhost, or a local file).', true);
        return;
      }
      try {
        const item = new ClipboardItem({
          'text/plain': new Blob([result.code], { type: 'text/plain' }),
          'image/png': codeImage(result.code)
        });
        await navigator.clipboard.write([item]);
      } catch (error) {
        showCopyDialog(`Could not copy text and image: ${error.message}`, true);
        return;
      }
      showCopyDialog($('message').value === message ? 'Morse code copied as text and image.' : 'Previous message copied as text and image.');
    }

    function renderPlaying(text) {
      const characters = [], codes = [], symbols = [];
      $('message-highlight').replaceChildren();
      $('encoded').replaceChildren();
      for (const character of text) {
        if (/\s/.test(character)) {
          $('message-highlight').append(character);
        } else {
          const letter = document.createElement('span');
          letter.textContent = character;
          $('message-highlight').append(letter);
          for (const expanded of character.toUpperCase()) characters.push(letter);
        }
      }
      const words = text.toUpperCase().trim().split(/\s+/).filter(Boolean);
      words.forEach(word => {
        const wordGroup = document.createElement('span');
        wordGroup.className = 'morse-word';
        [...word].forEach((character, characterIndex) => {
          if (characterIndex) wordGroup.append('   ');
          const code = document.createElement('span');
          code.className = 'morse-symbols morse-letter';
          const parts = [];
          [...MORSE[character]].forEach(symbol => {
            const part = document.createElement('span');
            part.textContent = displayMorse(symbol);
            code.append(part);
            parts.push(part);
          });
          wordGroup.append(code);
          codes.push(code);
          symbols.push(parts);
        });
        $('encoded').append(wordGroup);
      });
      $('message-highlight').hidden = false;
      $('message-input').classList.add('playing');
      $('message-highlight').scrollTop = $('message').scrollTop;
      return { characters, codes, symbols, currentCharacter: null, currentSymbol: null };
    }

    function markPlaying(preview, event) {
      if (preview.currentCharacter !== null) {
        preview.characters[preview.currentCharacter].classList.remove('current-character');
        preview.codes[preview.currentCharacter].classList.remove('current-character');
      }
      if (preview.currentSymbol) preview.currentSymbol.classList.remove('current-symbol');
      preview.currentCharacter = event.characterIndex;
      preview.currentSymbol = preview.symbols[event.characterIndex][event.symbolIndex];
      preview.characters[event.characterIndex].classList.add('current-character');
      preview.codes[event.characterIndex].classList.add('current-character');
      preview.currentSymbol.classList.add('current-symbol');
      const field = $('message');
      const letter = preview.characters[event.characterIndex];
      if (letter.offsetTop < field.scrollTop) field.scrollTop = letter.offsetTop;
      else if (letter.offsetTop + letter.offsetHeight > field.scrollTop + field.clientHeight) {
        field.scrollTop = letter.offsetTop + letter.offsetHeight - field.clientHeight;
      }
      $('message-highlight').scrollTop = field.scrollTop;
    }

    function stopPlayback(message = '', finished = false) {
      playbackVersion++;
      if (playback) {
        const active = playback;
        const wasPlaying = ['Playing.', 'Paused.'].includes($(active.feedbackId).textContent);
        playback = null;
        active.timers.forEach(clearTimeout);
        if (active.oscillator) {
          active.oscillator.stop();
          active.oscillator.disconnect();
          active.gain.disconnect();
        }
        if (active.lampId) $(active.lampId).classList.remove('on');
        if (active.stopId) $(active.stopId).disabled = true;
        if (active.pauseId) {
          $(active.pauseId).textContent = 'Pause';
          $(active.pauseId).disabled = true;
        }
        if (active.reference) {
          active.reference.item.classList.remove('reference-playing');
          active.reference.symbols.forEach(symbol => symbol.classList.remove('current-symbol'));
        }
        if (active.feedbackId === 'play-status') {
          $('message-input').classList.remove('playing');
          $('message-highlight').hidden = true;
          updateMessage();
        }
        if (message && wasPlaying) {
          setStatus(active.feedbackId, message);
        }
        if (finished && active.onFinish) active.onFinish(active.endTime);
      }
    }

    function schedulePlayback(active, offset = 0) {
      const lead = active.sound ? (active.feedbackId === 'key-status' ? 0.005 : 0.08) : 0;
      active.position = offset;
      active.startedAt = performance.now() + lead * 1000 - offset * 1000;
      active.signaling = false;
      active.endTime = active.startedAt + active.timeline.duration * 1000;
      if (active.sound) {
        let oscillator, gain;
        try {
          oscillator = audioContext.createOscillator();
          gain = audioContext.createGain();
        } catch (error) {
          if (oscillator) oscillator.disconnect();
          throw error;
        }
        active.oscillator = oscillator;
        active.gain = gain;
        try {
          const start = audioContext.currentTime + lead;
          oscillator.frequency.value = 600;
          gain.gain.setValueAtTime(0, audioContext.currentTime);
          active.timeline.events.forEach(event => {
            if (event.start + event.duration <= offset) return;
            const on = start + Math.max(0, event.start - offset);
            const off = start + event.start + event.duration - offset;
            const ramp = Math.min(0.005, (off - on) / 2);
            gain.gain.setValueAtTime(0, on);
            gain.gain.linearRampToValueAtTime(0.18, on + ramp);
            gain.gain.setValueAtTime(0.18, off - ramp);
            gain.gain.linearRampToValueAtTime(0, off);
          });
          oscillator.connect(gain);
          gain.connect(audioContext.destination);
          oscillator.start();
        } catch (error) {
          oscillator.disconnect();
          gain.disconnect();
          active.oscillator = null;
          active.gain = null;
          throw error;
        }
      }
      const markEvent = event => {
        active.signaling = true;
        updateLight(active);
        if (active.preview) markPlaying(active.preview, event);
        if (active.reference) active.reference.symbols[event.symbolIndex].classList.add('current-symbol');
      };
      active.timeline.events.forEach(event => {
        if (event.start + event.duration <= offset) return;
        const startDelay = Math.max(0, active.startedAt + event.start * 1000 - performance.now());
        if (event.start < offset) markEvent(event);
        else active.timers.push(setTimeout(() => markEvent(event), startDelay));
        active.timers.push(setTimeout(() => {
          active.signaling = false;
          updateLight(active);
          if (active.reference) active.reference.symbols[event.symbolIndex].classList.remove('current-symbol');
        }, Math.max(0, active.startedAt + (event.start + event.duration) * 1000 - performance.now())));
      });
      const completionMessage = active.feedbackId === 'guess-status'
        ? 'Your turn: enter the character you heard.'
        : 'Finished.';
      active.timers.push(setTimeout(() => stopPlayback(completionMessage, true),
        Math.max(0, active.endTime - performance.now())));
    }

    function pausePlayback() {
      if (!playback || playback.feedbackId !== 'play-status' || playback.paused) return;
      const active = playback;
      active.position = Math.min(active.timeline.duration,
        Math.max(0, (performance.now() - active.startedAt) / 1000));
      active.timers.forEach(clearTimeout);
      active.timers = [];
      if (active.oscillator) {
        active.oscillator.stop();
        active.oscillator.disconnect();
        active.gain.disconnect();
        active.oscillator = null;
        active.gain = null;
      }
      active.signaling = false;
      if (active.lampId) $(active.lampId).classList.remove('on');
      active.paused = true;
      $('pause').textContent = 'Continue';
      setStatus(active.feedbackId, 'Paused.');
    }

    async function resumePlayback() {
      if (!playback || playback.feedbackId !== 'play-status' || !playback.paused) return;
      const active = playback;
      if (active.sound) {
        try {
          if (audioContext.state !== 'running') await audioContext.resume();
          if (audioContext.state !== 'running') throw new Error('Audio could not be started');
        } catch (error) {
          setStatus(active.feedbackId, `Sound unavailable: ${error.message}. Try screen light instead.`, true);
          return;
        }
      }
      if (playback !== active) return;
      active.paused = false;
      $('pause').textContent = 'Pause';
      setStatus(active.feedbackId, 'Playing.');
      try {
        schedulePlayback(active, active.position);
      } catch (error) {
        stopPlayback();
        setStatus(active.feedbackId, `Sound unavailable: ${error.message}. Try screen light instead.`, true);
      }
    }

    async function playText(text, feedbackId = 'play-status', onFinish = null, reference = null) {
      if (feedbackId !== 'key-status') cancelKeyInput();
      stopPlayback('Stopped.');
      const version = playbackVersion;
      const result = encode(text);
      if (!result.code) { setStatus(feedbackId, 'Enter a message first.', true); return false; }
      if (result.unsupported.length) { setStatus(feedbackId, `Unsupported characters: ${result.unsupported.join(' ')}`, true); return false; }
      let sound = $('sound').checked;
      let soundError = '';
      const lightId = reference ? null : feedbackId === 'guess-status' ? 'listen-light' : feedbackId === 'key-status' ? 'key-light' : 'send-light';
      if (!sound && !reference && !$(lightId).checked) { setStatus(feedbackId, 'Turn on sound or this light first.', true); return false; }
      if (sound) {
        try {
          const AudioContext = window.AudioContext || window.webkitAudioContext;
          if (!AudioContext) throw new Error('Web Audio is not available');
          if (!audioContext) audioContext = new AudioContext();
          if (audioContext.state !== 'running') await audioContext.resume();
          if (audioContext.state !== 'running') throw new Error('Audio could not be started');
        } catch (error) {
          if (version !== playbackVersion) return false;
          if (!reference) {
            setStatus(feedbackId, `Sound unavailable: ${error.message}. Try screen light instead.`, true);
            return false;
          }
          sound = false;
          soundError = `Sound unavailable: ${error.message}. Showing the pattern instead.`;
        }
      }
      if (version !== playbackVersion || (feedbackId === 'play-status' && $('message').value !== text)) return false;
      const timeline = makeTimeline(text, Number($('wpm').value),
        feedbackId === 'play-status' && $('longer-pauses').checked ? Number($('pause-factor').value) : 1);
      const active = {
        timers: [], oscillator: null, gain: null, feedbackId, lightId, onFinish, signaling: false, reference,
        timeline, sound,
        lampId: reference ? null : feedbackId === 'guess-status' ? 'listen-lamp' : feedbackId === 'key-status' ? 'key-lamp' : 'send-lamp',
        stopId: reference ? null : feedbackId === 'guess-status' ? 'listen-stop' : null,
        pauseId: feedbackId === 'play-status' ? 'pause' : null
      };
      playback = active;
      if (feedbackId === 'play-status') active.preview = renderPlaying(text);
      if (reference) reference.item.classList.add('reference-playing');
      if (active.stopId) $(active.stopId).disabled = false;
      if (active.pauseId) $(active.pauseId).disabled = false;
      if (feedbackId !== 'key-status') setStatus(feedbackId, soundError || 'Playing.', !!soundError);
      try {
        schedulePlayback(active);
      } catch (error) {
        if (reference) {
          active.sound = false;
          setStatus(feedbackId, `Sound unavailable: ${error.message}. Showing the pattern instead.`, true);
          try {
            schedulePlayback(active);
            return true;
          } catch (fallbackError) {
            stopPlayback();
            setStatus(feedbackId, `Playback unavailable: ${fallbackError.message}`, true);
            return false;
          }
        }
        stopPlayback();
        setStatus(feedbackId, `Sound unavailable: ${error.message}. Try screen light instead.`, true);
        return false;
      }
      return true;
    }

    function updateLight(active) {
      if (!active.lampId) return;
      $(active.lampId).classList.toggle('on', active.signaling && $(active.lightId).checked);
    }

    ['send-light', 'listen-light', 'key-light'].forEach(id => {
      $(id).addEventListener('change', () => {
        if (playback && playback.lightId === id) updateLight(playback);
        if (id === 'key-light' && straightStarted !== null) $('key-lamp').classList.toggle('on', $('key-light').checked);
        saveSetting(id);
      });
    });

    function randomCharacter(previous, characters = practiceCharacters) {
      const choices = characters.includes(previous) ? characters.replace(previous, '') : characters;
      return choices[Math.floor(Math.random() * choices.length)];
    }

    function buildListeningKeyboard() {
      listeningKeyButtons = [];
      const rows = ['1234567890', 'QWERTYUIOP', 'ASDFGHJKL', 'ZXCVBNM'];
      $('listen-keyboard').replaceChildren(...rows.map(characters => {
        const row = document.createElement('div');
        row.className = 'listen-keyboard-row';
        [...characters].forEach(character => {
          const button = document.createElement('button');
          button.type = 'button';
          button.textContent = character;
          button.disabled = true;
          button.addEventListener('click', () => checkListeningGuess(character));
          row.append(button);
          listeningKeyButtons.push(button);
        });
        return row;
      }));
    }

    function setListeningKeyboardEnabled(enabled) {
      listeningKeyButtons.forEach(button => { button.disabled = !enabled; });
    }

    function cancelAttemptTimer() {
      if (attemptTimer !== null) clearTimeout(attemptTimer);
      attemptTimer = null;
      attemptDeadline = null;
    }

    function finishAttempt() {
      if (!keyed) { cancelAttemptTimer(); return; }
      const target = targetCharacter;
      const answer = keyed;
      const expected = MORSE[target];
      const correct = keyed === expected;
      let recalibrate = false;
      if (autoTiming()) {
        updateAutoTiming(expected, correct);
        const ambiguous = !correct && autoDurations.length === expected.length &&
          [...expected].every(symbol => symbol === expected[0]);
        autoAmbiguousFailures = ambiguous ? autoAmbiguousFailures + 1 : 0;
        recalibrate = autoAmbiguousFailures >= 3;
      }
      if (correct) {
        newKeyTarget();
      } else if (recalibrate) {
        calibrationRetryTarget = target;
        autoUnit = null;
        autoDashRatio = null;
        autoThresholdFactor = null;
        interSymbolGap = null;
        newKeyTarget();
        updateStraightTiming();
      } else resetKey();
      const parts = correct ?
        [`${target}: Correct `, { code: answer }] :
        [`${target}: Sent `, { code: answer }, '; expected ', { code: expected }];
      setMorseStatus('last-result', parts, !correct);
      if (recalibrate) setStatus('key-status', 'Auto needs to recalibrate. Send R, then retry the same character.');
    }

    function scheduleAttempt(deadline) {
      if (!keyed) return;
      cancelAttemptTimer();
      attemptDeadline = deadline;
      attemptTimer = setTimeout(finishAttempt, Math.max(0, deadline - performance.now()));
    }

    function prepareForInput() {
      if (attemptDeadline === null && paddleState && paddleState.elementActive &&
          !held('dot') && !held('dash') && !paddleState.memory.dot && !paddleState.memory.dash &&
          playback && playback.feedbackId === 'key-status' && performance.now() >= playback.endTime) {
        stopPlayback('', true);
      }
      if (attemptDeadline === null) return;
      if (performance.now() >= attemptDeadline) finishAttempt();
      else cancelAttemptTimer();
    }

    function autoTiming() {
      return $('key-mode').value === 'straight' && $('timing-mode').value === 'auto';
    }

    function updateStraightTiming() {
      if (autoTiming()) {
        $('straight-timing').textContent = '';
        $('auto-speed').hidden = autoUnit === null;
        if (autoUnit !== null) $('auto-speed').textContent = `≈ ${Math.round(1200 / autoUnit)} WPM`;
        return;
      }
      const unit = 1200 / Number($('wpm').value);
      $('auto-speed').hidden = false;
      $('auto-speed').textContent = `${$('wpm').value} WPM`;
      $('straight-timing').textContent = `At this speed, a dot is about ${Math.round(unit)} ms and a dash ${Math.round(3 * unit)} ms; presses under ${Math.round(2 * unit)} ms count as dots.`;
    }

    function cancelKeyInput(signalFinished = false) {
      if (!signalFinished && straightStarted !== null && autoTiming() && autoUnit === null) autoSamples = [];
      inputVersion++;
      cancelAttemptTimer();
      const hadInput = straightStarted !== null || paddleState !== null;
      straightStarted = null;
      lastSignalEnd = null;
      straightSources.clear();
      $('straight').classList.remove('pressed');
      $('key-lamp').classList.remove('on');
      if (straightTone) {
        const { oscillator, gain } = straightTone;
        const now = audioContext.currentTime;
        gain.gain.cancelScheduledValues(now);
        gain.gain.setValueAtTime(gain.gain.value, now);
        gain.gain.linearRampToValueAtTime(0, now + 0.005);
        oscillator.stop(now + 0.005);
        straightTone = null;
      }
      if (paddleTimer !== null) clearTimeout(paddleTimer);
      paddleTimer = null;
      paddleState = null;
      paddles.dot.clear();
      paddles.dash.clear();
      pointerSides.clear();
      mouseSides.clear();
      $('dot').classList.remove('pressed');
      $('dash').classList.remove('pressed');
      if (hadInput) stopPlayback();
    }

    function resetKey() {
      cancelKeyInput();
      keyed = '';
      autoDurations = [];
      $('key-code').textContent = autoTiming() && autoUnit === null ? 'Measuring speed...' : 'No signals yet';
      setStatus('key-status', '');
    }
    function newKeyTarget(retryTarget = null) {
      const measuring = autoTiming() && autoUnit === null;
      if (measuring) autoSamples = [];
      autoAmbiguousFailures = 0;
      targetCharacter = measuring ? 'R' : retryTarget || randomCharacter(targetCharacter, practiceGroups[$('practice-group').value]);
      $('target').textContent = targetCharacter;
      $('calibration-pattern').hidden = !measuring;
      resetKey();
    }

    function measureAuto(duration, gap) {
      autoSamples.push({ duration, gap });
      if (autoSamples.length > 3) autoSamples.shift();
      if (autoSamples.length < 3) return;
      // R supplies two dots around a dash; keep measuring until they are distinguishable.
      const [first, dash, last] = autoSamples;
      const dot = (first.duration + last.duration) / 2;
      if (Math.min(first.duration, last.duration) < 10 ||
          Math.max(first.duration, last.duration) > 2 * Math.min(first.duration, last.duration) ||
          dash.duration < 1.5 * dot || dash.duration > 6 * dot ||
          Math.max(first.duration, last.duration) >= (dot + Math.min(dash.duration, 3 * dot)) / 2) return;
      const gaps = [dash.gap, last.gap].filter(value =>
        value !== null && Number.isFinite(value) && value > 0);
      interSymbolGap = gaps.length
        ? Math.min(4 * dot, gaps.reduce((total, value) => total + value, 0) / gaps.length)
        : null;
      autoUnit = dot;
      autoDashRatio = dash.duration / dot;
      autoThresholdFactor = (dot + Math.min(dash.duration, 3 * dot)) / (2 * dot);
      autoSamples = [];
      updateStraightTiming();
      const retryTarget = calibrationRetryTarget;
      calibrationRetryTarget = null;
      newKeyTarget(retryTarget);
    }

    function updateAutoTiming(expected, correct) {
      if (autoDurations.length !== expected.length) return;
      const dots = autoDurations.filter((_, index) => expected[index] === '.');
      const dashes = autoDurations.filter((_, index) => expected[index] === '-');
      const average = values => values.reduce((sum, value) => sum + value, 0) / values.length;
      const dot = dots.length ? average(dots) : null;
      const dash = dashes.length ? average(dashes) : null;
      // On an error, only learn from a complete, clearly separated mixed pattern.
      if (!correct && (!dots.length || !dashes.length ||
          Math.max(...dots) * 1.5 > Math.min(...dashes) ||
          Math.max(...dots) > 2 * Math.min(...dots) ||
          Math.max(...dashes) > 2 * Math.min(...dashes))) return;
      const samples = autoDurations.map((duration, index) =>
        Math.max(autoUnit / 2, Math.min(2 * autoUnit, duration / (expected[index] === '.' ? 1 : autoDashRatio))));
      autoUnit = 0.9 * autoUnit + 0.1 * average(samples);
      if (dot !== null && dash !== null && dash >= 1.5 * dot) {
        const factor = (1 + Math.min(dash / dot, 3)) / 2;
        autoThresholdFactor = 0.9 * autoThresholdFactor + 0.1 * factor;
        autoDashRatio = 0.9 * autoDashRatio + 0.1 * Math.min(dash / dot, 6);
      }
      updateStraightTiming();
    }

    function recordSymbol(symbol) {
      if (keyed.length >= 6) return;
      keyed += symbol;
      $('key-code').replaceChildren(morseSpan(keyed));
      setStatus('key-status', '');
    }

    function characterGapMs(unit, useLearnedGap = false) {
      const expected = MORSE[targetCharacter];
      if (keyed !== expected && keyed.length < 6) {
        const learnedGap = useLearnedGap && interSymbolGap !== null
          ? 2 * Math.min(interSymbolGap, 4 * unit)
          : 0;
        return Math.max(5 * unit, learnedGap);
      }
      return 3 * unit;
    }

    async function startStraightTone(version) {
      try {
        const AudioContext = window.AudioContext || window.webkitAudioContext;
        if (!AudioContext) throw new Error('Web Audio is not available');
        if (!audioContext) audioContext = new AudioContext();
        if (audioContext.state !== 'running') await audioContext.resume();
        if (audioContext.state !== 'running') throw new Error('Audio could not be started');
        if (version !== inputVersion || straightStarted === null) return;
        const oscillator = audioContext.createOscillator();
        const gain = audioContext.createGain();
        oscillator.frequency.value = 600;
        gain.gain.setValueAtTime(0, audioContext.currentTime);
        gain.gain.linearRampToValueAtTime(0.18, audioContext.currentTime + 0.005);
        oscillator.connect(gain);
        gain.connect(audioContext.destination);
        oscillator.onended = () => { oscillator.disconnect(); gain.disconnect(); };
        oscillator.start();
        straightTone = { oscillator, gain };
      } catch (error) {
        if (version === inputVersion) setStatus('key-status', `Sound unavailable: ${error.message}. Try the light instead.`, true);
      }
    }

    function straightDown(source) {
      if (straightSources.has(source)) return;
      if (straightSources.size === 0) {
        prepareForInput();
        stopPlayback('Stopped.');
        const unit = autoTiming() && autoUnit !== null ? autoUnit : 1200 / Number($('wpm').value);
        const time = performance.now();
        straightStarted = {
          time, unit,
          gap: lastSignalEnd === null ? null : time - lastSignalEnd,
          threshold: autoTiming() && autoThresholdFactor !== null ? autoThresholdFactor * unit : 2 * unit
        };
        if (!calibrationRetryTarget) setStatus('key-status', '');
        $('straight').classList.add('pressed');
        $('key-lamp').classList.toggle('on', $('key-light').checked);
        if ($('sound').checked) startStraightTone(++inputVersion);
      }
      straightSources.add(source);
    }

    function straightUp(source) {
      if (!straightSources.delete(source) || straightSources.size || straightStarted === null) return;
      const duration = performance.now() - straightStarted.time;
      const unit = straightStarted.unit;
      const gap = straightStarted.gap;
      const previousKeyed = keyed;
      const threshold = straightStarted.threshold;
      cancelKeyInput(true);
      if (autoTiming() && autoUnit === null) {
        measureAuto(duration, gap);
        if (autoUnit === null) lastSignalEnd = performance.now();
        return;
      }
      const symbol = duration < threshold ? '.' : '-';
      if (autoTiming() && duration > 0 && keyed.length < 6) autoDurations.push(duration);
      recordSymbol(symbol);
      const end = performance.now();
      const expected = MORSE[targetCharacter];
      if (gap !== null && previousKeyed && expected.startsWith(previousKeyed) &&
          previousKeyed.length < expected.length && expected.startsWith(keyed)) {
        const observedGap = Math.min(gap, 4 * unit);
        interSymbolGap = interSymbolGap === null
          ? observedGap
          : 0.9 * interSymbolGap + 0.1 * observedGap;
      }
      lastSignalEnd = end;
      scheduleAttempt(end + characterGapMs(unit, true));
    }

    function held(side) { return paddles[side].size > 0; }

    async function nextPaddleElement(version) {
      if (version !== inputVersion || !paddleState) return;
      const state = paddleState;
      const other = state.current === 'dot' ? 'dash' : 'dot';
      const side = (held(other) || state.memory[other]) ? other :
        (held(state.current) || state.memory[state.current]) ? state.current : null;
      if (!side) { state.busy = false; schedulePaddleAttempt(state); return; }
      state.busy = true;
      state.elementActive = true;
      state.current = side;
      state.memory[side] = false;
      state.squeezed = held('dot') && held('dash');
      const wpm = Number($('wpm').value);
      const started = await playText(side === 'dot' ? 'E' : 'T', 'key-status', endTime => {
        if (version !== inputVersion || !paddleState) return;
        state.elementActive = false;
        state.lastEnd = endTime;
        state.unit = 1200 / wpm;
        schedulePaddleAttempt(state);
        const nextLead = $('sound').checked ? 5 : 0;
        paddleTimer = setTimeout(() => {
          paddleTimer = null;
          nextPaddleElement(version);
        }, Math.max(0, state.lastEnd + 1200 / wpm - nextLead - performance.now()));
      });
      if (version !== inputVersion) return;
      if (!started) { cancelKeyInput(); return; }
      recordSymbol(side === 'dot' ? '.' : '-');
    }

    function schedulePaddleAttempt(state) {
      if (state !== paddleState || state.elementActive || state.lastEnd === null ||
          held('dot') || held('dash') || state.memory.dot || state.memory.dash) return;
      scheduleAttempt(state.lastEnd + characterGapMs(state.unit));
    }

    function paddleDown(side, source) {
      if (paddles[side].has(source)) return;
      prepareForInput();
      if (!paddleState) {
        stopPlayback('Stopped.');
        paddleState = {
          current: side === 'dot' ? 'dash' : 'dot', busy: false, elementActive: false,
          lastEnd: null, unit: 0, squeezed: false, memory: { dot: false, dash: false }
        };
      }
      const wasHeld = held(side);
      paddles[side].add(source);
      $(side).classList.add('pressed');
      if (!wasHeld && paddleState.busy) paddleState.memory[side] = true;
      if (held('dot') && held('dash')) paddleState.squeezed = true;
      if (!paddleState.busy) nextPaddleElement(inputVersion);
    }

    function paddleUp(side, source) {
      if (!paddles[side].delete(source)) return;
      if (!held(side)) $(side).classList.remove('pressed');
      if (paddleState && !held('dot') && !held('dash') && paddleState.squeezed) {
        paddleState.memory.dot = false;
        paddleState.memory.dash = false;
      }
      if (paddleState) schedulePaddleAttempt(paddleState);
    }

    $('message').addEventListener('input', updateMessage);
    [['code-smaller', -10], ['code-larger', 10]].forEach(([id, change]) => {
      $(id).addEventListener('click', () => {
        $('code-size').value = String(Number($('code-size').value) + change);
        updateCodeSize();
        saveSetting('code-size');
      });
    });
    $('copy-code').addEventListener('click', copyCode);
    $('copy-dialog').addEventListener('keydown', event => {
      if (event.key === 'Escape') {
        event.preventDefault();
        $('copy-dialog').close();
      }
    });
    $('message').addEventListener('scroll', () => { $('message-highlight').scrollTop = $('message').scrollTop; });
    $('wpm').addEventListener('input', () => {
      $('speed').textContent = $('wpm').value;
      updateStraightTiming();
      saveSetting('wpm');
    });
    $('sound').addEventListener('change', () => saveSetting('sound'));
    $('longer-pauses').addEventListener('change', () => {
      $('pause-factor').disabled = !$('longer-pauses').checked;
      saveSetting('longer-pauses');
    });
    $('pause-factor').addEventListener('change', () => saveSetting('pause-factor'));
    $('play').addEventListener('click', () => playText($('message').value));
    $('pause').addEventListener('click', () => {
      if (playback && playback.paused) resumePlayback();
      else pausePlayback();
    });
    function cancelListeningAdvance() {
      if (listeningAdvanceTimer !== null) {
        clearTimeout(listeningAdvanceTimer);
        listeningAdvanceTimer = null;
      }
      $('listen-countdown').hidden = true;
    }
    $('listen-stop').addEventListener('click', () => {
      cancelListeningAdvance();
      listeningLocked = false;
      setListeningKeyboardEnabled(!!listeningCharacter);
      stopPlayback('Stopped.');
    });
    function startListeningCharacter() {
      cancelListeningAdvance();
      listeningLocked = false;
      listeningCharacter = randomCharacter(listeningCharacter, practiceGroups[$('listen-group').value]);
      listeningFailures = 0;
      setListeningKeyboardEnabled(true);
      $('listen-pattern').textContent = displayMorse(MORSE[listeningCharacter]);
      $('listen-repeat').disabled = false;
      setStatus('guess-status', 'What character was that?');
      playText(listeningCharacter, 'guess-status');
    }
    $('listen-new').addEventListener('click', startListeningCharacter);
    $('listen-repeat').addEventListener('click', () => playText(listeningCharacter, 'guess-status'));
    $('show-pattern').addEventListener('change', () => {
      $('listen-pattern').hidden = !$('show-pattern').checked;
      saveSetting('show-pattern');
    });
    $('listen-group').addEventListener('change', () => {
      saveSetting('listen-group');
      startListeningCharacter();
    });
    function startListeningCountdown() {
      const deadline = performance.now() + 4000;
      $('listen-countdown').hidden = false;
      function updateCountdown() {
        const remaining = deadline - performance.now();
        if (remaining <= 0) {
          startListeningCharacter();
          return;
        }
        const seconds = Math.ceil(remaining / 1000);
        $('listen-countdown-text').textContent = `Next character in ${seconds}…`;
        listeningAdvanceTimer = setTimeout(updateCountdown, remaining - (seconds - 1) * 1000);
      }
      updateCountdown();
    }
    function checkListeningGuess(value) {
      if (!listeningCharacter || listeningLocked) return;
      const guess = value.toUpperCase();
      if (guess === listeningCharacter) {
        listeningFailures = 0;
        listeningLocked = true;
        setListeningKeyboardEnabled(false);
        setStatus('guess-status', 'Correct!');
        listeningAdvanceTimer = setTimeout(startListeningCharacter, 700);
      } else {
        listeningFailures++;
        if (listeningFailures >= 3) {
          listeningLocked = true;
          setListeningKeyboardEnabled(false);
          setMorseStatus('guess-status', [`The answer is ${listeningCharacter}: `, { code: MORSE[listeningCharacter] }]);
          startListeningCountdown();
        } else {
          setStatus('guess-status', `Not quite. Try again (${listeningFailures} of 3).`, true);
        }
      }
    }
    document.addEventListener('keydown', event => {
      if (event.altKey || event.ctrlKey || event.metaKey || event.repeat) return;
      const target = event.target;
      if (target.closest('input, textarea, select, dialog[open], [contenteditable]:not([contenteditable="false"])')) return;
      if (!listeningCharacter || listeningLocked) return;
      const guess = event.key.toUpperCase();
      if (!/^[A-Z0-9]$/.test(guess)) return;
      event.preventDefault();
      event.stopImmediatePropagation();
      checkListeningGuess(guess);
    }, true);
    $('practice-group').addEventListener('change', () => {
      calibrationRetryTarget = null;
      newKeyTarget();
      saveSetting('practice-group');
    });
    $('timing-mode').addEventListener('change', () => {
      autoUnit = null;
      autoDashRatio = null;
      autoThresholdFactor = null;
      autoSamples = [];
      calibrationRetryTarget = null;
      interSymbolGap = null;
      lastSignalEnd = null;
      setStatus('last-result', '');
      newKeyTarget();
      updateStraightTiming();
      saveSetting('timing-mode');
    });
    function updateKeyMode() {
      resetKey();
      const straight = $('key-mode').value === 'straight';
      $('timing-control').hidden = !straight;
      $('straight').hidden = !straight;
      $('straight-help').hidden = !straight;
      $('dot').hidden = straight;
      $('dash').hidden = straight;
      $('paddle-help').hidden = straight;
      const measuring = autoTiming() && autoUnit === null;
      if (measuring !== !$('calibration-pattern').hidden) newKeyTarget();
      updateStraightTiming();
    }
    $('key-mode').addEventListener('change', () => {
      calibrationRetryTarget = null;
      autoAmbiguousFailures = 0;
      updateKeyMode();
      saveSetting('key-mode');
    });
    window.addEventListener('pageshow', updateKeyMode);

    function pressInput(side, source) {
      if (side === 'straight') straightDown(source);
      else paddleDown(side, source);
    }
    function releaseInput(side, source) {
      if (side === 'straight') straightUp(source);
      else paddleUp(side, source);
    }
    $('key-surface').addEventListener('mousedown', event => {
      const button = event.target.closest('button');
      if (!button || (event.button !== 0 && event.button !== 2)) return;
      let side = button.id;
      if (side === 'straight' && event.button !== 0) return;
      if (side !== 'straight' && event.button === 2) side = side === 'dot' ? 'dash' : 'dot';
      const source = `mouse-${event.button}`;
      if (mouseSides.has(source)) return;
      event.preventDefault();
      button.focus({ preventScroll: true });
      pressInput(side, source);
      mouseSides.set(source, side);
    });
    document.addEventListener('mouseup', event => {
      const source = `mouse-${event.button}`;
      const side = mouseSides.get(source);
      if (!side) return;
      mouseSides.delete(source);
      releaseInput(side, source);
    });
    $('key-surface').addEventListener('contextmenu', event => {
      if ($('key-mode').value === 'paddle') event.preventDefault();
    });
    $('key-surface').addEventListener('pointerdown', event => {
      if (event.pointerType === 'mouse') return;
      const button = event.target.closest('button');
      if (!button) return;
      event.preventDefault();
      const source = `pointer-${event.pointerId}`;
      button.setPointerCapture(event.pointerId);
      pressInput(button.id, source);
      pointerSides.set(source, button.id);
    });
    function releasePointer(event) {
      const source = `pointer-${event.pointerId}`;
      const side = pointerSides.get(source);
      if (!side) return;
      pointerSides.delete(source);
      releaseInput(side, source);
    }
    $('key-surface').addEventListener('pointerup', releasePointer);
    function cancelPointer(event) {
      if (pointerSides.has(`pointer-${event.pointerId}`)) cancelKeyInput();
    }
    $('key-surface').addEventListener('pointercancel', cancelPointer);
    $('key-surface').addEventListener('lostpointercapture', cancelPointer);
    ['straight', 'dot', 'dash'].forEach(side => $(side).addEventListener('click', event => {
      if (event.detail !== 0) return;
      pressInput(side, 'accessible-click');
      releaseInput(side, 'accessible-click');
    }));
    document.addEventListener('keydown', event => {
      if (event.altKey || event.ctrlKey || event.metaKey || event.repeat) return;
      const target = event.target;
      const onKey = target === $('straight') || target === $('dot') || target === $('dash');
      if (!onKey && target.closest('input, textarea, select, button, a, summary, [contenteditable]:not([contenteditable="false"])')) return;
      let side = null;
      if ($('key-mode').value === 'straight' && (event.key === ' ' || (onKey && event.key === 'Enter'))) side = 'straight';
      if ($('key-mode').value === 'paddle') {
        if (event.code === 'KeyZ') side = 'dot';
        else if (event.code === 'KeyX') side = 'dash';
        else if (onKey && (event.key === ' ' || event.key === 'Enter')) side = target.id;
      }
      if (!side) return;
      event.preventDefault();
      pressInput(side, `keyboard-${event.code}`);
    });
    document.addEventListener('keyup', event => {
      const source = `keyboard-${event.code}`;
      for (const side of ['straight', 'dot', 'dash']) releaseInput(side, source);
    });
    window.addEventListener('blur', () => cancelKeyInput());
    document.addEventListener('visibilitychange', () => {
      if (document.hidden) {
        cancelKeyInput();
        stopPlayback('Stopped.');
      }
    });
    Object.entries(MORSE).forEach(([character, code]) => {
      const item = document.createElement('button');
      const label = document.createElement('strong');
      const symbols = document.createElement('code');
      item.type = 'button';
      item.setAttribute('aria-label', `Play ${character} in Morse code`);
      label.textContent = character;
      symbols.className = 'morse-symbols';
      const parts = [...code].map(symbol => {
        const part = document.createElement('span');
        part.textContent = displayMorse(symbol);
        return part;
      });
      symbols.append(...parts);
      item.append(label, symbols);
      item.addEventListener('click', () => playText(character, 'reference-status', null, { item, symbols: parts }));
      $('reference').append(item);
    });
    loadSettings();
    updateCodeSize();
    $('pause-factor').disabled = !$('longer-pauses').checked;
    let messageCodeOpen = $('message-code').open;
    $('message-code').addEventListener('toggle', () => {
      if ($('message-code').open === messageCodeOpen) return;
      messageCodeOpen = $('message-code').open;
      saveSetting('message-code');
    });
    updateMessage();
    $('speed').textContent = $('wpm').value;
    $('listen-pattern').hidden = !$('show-pattern').checked;
    buildListeningKeyboard();
    newKeyTarget();
    updateKeyMode();
  </script>
</body>
</html>
)AREDN_MORSE";
