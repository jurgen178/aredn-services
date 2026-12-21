const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const root = path.join(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'morse-playground.html'), 'utf8');
const header = fs.readFileSync(path.join(root, 'MorsePlaygroundPage.h'), 'utf8');
assert.equal(header.split('R"AREDN_MORSE(')[1].split(')AREDN_MORSE";')[0], html,
  'Regenerate MorsePlaygroundPage.h from the standalone HTML');
assert.match(html, /<option value="auto" selected>Auto<\/option>/, 'Auto is the default timing mode');
assert.match(html, /<a class="header-label-link" href="\/"[^>]*>AREDN · Local services<\/a>/,
  'the header links to the services portal');
assert.match(html, /<p class="header-label standalone-header"><a class="header-label-link" href="https:\/\/bitfabrik\.io\/tools\.html">Tools \| bitfabrik\.io<\/a><\/p>/,
  'the standalone header links to the tools overview');
assert.match(html, /\.standalone-header \{ display: block;[^}]*\}/,
  'the standalone header is visible by default');
assert.match(html, /\.controller-page \.standalone-header \{ display: none; \}/,
  'the standalone header is hidden on the controller page');
assert.match(html, /<p class="experimental-note">EXPERIMENTAL ESP32 WEB SERVICE · <a href="https:\/\/github\.com\/jurgen178\/aredn-services" target="_blank" rel="noopener noreferrer">Project on GitHub<\/a><\/p>/,
  'the controller page links to the project');
assert.match(html, /\.header-label, \.experimental-note \{ display: none; \}/,
  'the experimental note is hidden by default');
assert.match(html, /\.controller-page \.header-label, \.controller-page \.experimental-note \{ display: block; \}/,
  'the experimental note is shown on the controller page');
assert.ok(html.indexOf('<script data-page-context>') < html.indexOf('<body>'),
  'the page context is determined before the header can be rendered');
assert.match(html, /<details id="message-code" class="message-code" open>\s*<summary>Morse code<\/summary>[\s\S]*?<div id="encoded"/,
  'the message Morse code is expanded by default');
assert.match(fs.readFileSync(path.join(root, 'aredn-services.ino'), 'utf8'), /server\.on\("\/morse-playground", HTTP_GET/);
assert.match(fs.readFileSync(path.join(root, 'ServicePage.h'), 'utf8'), /href="\/morse-playground"/);
assert.doesNotMatch(fs.readFileSync(path.join(root, 'ToolsPage.h'), 'utf8'), /href="\/morse-playground"/);

function createEnvironment({ suspendedAudio = false, timingMode = 'fixed', storage = new Map(), storageError = null,
  location = { protocol: 'file:', pathname: '/C:/Arduino/aredn-services/morse-playground.html' } } = {}) {
  const elements = new Map();
  const listeners = {};
  const timers = new Map();
  let now = 0;
  let nextTimer = 0;
  let audio;
  let resumeAudio;
  function makeElement(id) {
      const classes = new Set();
      let text = '';
      return {
        id, value: '', checked: false, disabled: false, hidden: false, handlers: {}, children: [], attributes: {},
        get textContent() {
          return text + this.children.map(child => typeof child === 'string' ? child : child.textContent).join('');
        },
        set textContent(value) { text = value; this.children = []; },
        classList: {
          add: name => classes.add(name), remove: name => classes.delete(name),
          toggle(name, enabled) { if (enabled) classes.add(name); else classes.delete(name); },
          contains: name => classes.has(name)
        },
        addEventListener(type, fn) { this.handlers[type] = fn; },
        setAttribute(name, value) { this.attributes[name] = value; },
        append(...children) { this.children.push(...children); },
        replaceChildren(...children) { text = ''; this.children = children; },
        focus() { this.focused = true; }, closest(selector) { return selector === 'button' ? this : null; },
        setPointerCapture() {}
      };
  }
  function element(id) {
    if (!elements.has(id)) elements.set(id, makeElement(id));
    return elements.get(id);
  }
  element('message').value = 'CQ CQ DE AREDN';
  element('wpm').value = '15';
  element('pause-factor').value = '3';
  element('key-mode').value = 'straight';
  element('timing-mode').value = timingMode;
  element('practice-group').value = 'letters';
  element('pause').textContent = 'Pause';
  element('pause').disabled = true;
  element('message-code').open = true;
  element('listen-pattern').hidden = true;
  element('listen-countdown').hidden = true;
  element('sound').checked = true;
  for (const id of ['send-light', 'listen-light', 'key-light']) element(id).checked = true;
  class AudioContext {
    constructor() { this.state = suspendedAudio ? 'suspended' : 'running'; this.currentTime = 10; this.destination = {}; audio = this; }
    resume() {
      return new Promise(resolve => { resumeAudio = () => { this.state = 'running'; resolve(); }; });
    }
    createOscillator() {
      this.oscillator = { frequency: {}, connect() {}, start() {}, stop() { this.stopped = true; }, disconnect() {} };
      return this.oscillator;
    }
    createGain() {
      this.events = [];
      return { gain: {
        value: 0.18,
        cancelScheduledValues: time => this.events.push(['cancel', time]),
        setValueAtTime: (value, time) => this.events.push(['set', value, time]),
        linearRampToValueAtTime: (value, time) => this.events.push(['ramp', value, time])
      }, connect() {}, disconnect() {} };
    }
  }
  const document = {
    hidden: false, documentElement: makeElement('html'),
    getElementById: element, createElement: () => makeElement(''),
    addEventListener(type, fn) { listeners[type] = fn; }
  };
  const localStorage = {
    getItem(key) {
      if (storageError) throw Object.assign(new Error('Storage unavailable'), { name: storageError });
      return storage.has(key) ? storage.get(key) : null;
    },
    setItem(key, value) {
      if (storageError) throw Object.assign(new Error('Storage unavailable'), { name: storageError });
      storage.set(key, value);
    }
  };
  const context = vm.createContext({
    document, window: { AudioContext, localStorage, location, addEventListener(type, fn) { listeners[`window-${type}`] = fn; } },
    performance: { now: () => now },
    setTimeout(fn, delay) { const id = ++nextTimer; timers.set(id, { fn, time: now + delay }); return id; },
    clearTimeout(id) { timers.delete(id); }, console
  });
  vm.runInContext(html.match(/<script data-page-context>([\s\S]*?)<\/script>/)[1], context);
  vm.runInContext(html.match(/<script>([\s\S]*?)<\/script>/)[1], context);
  return {
    element, document, listeners, timers, audio: () => audio, resumeAudio: () => resumeAudio(),
    run: code => vm.runInContext(code, context),
    elapseWithoutTimers(ms) { now += ms; },
    async fireNextTimer() {
      const [id, timer] = [...timers.entries()].sort((a, b) => a[1].time - b[1].time)[0];
      timers.delete(id);
      now = Math.max(now, timer.time);
      timer.fn();
      await new Promise(setImmediate);
    },
    async advance(ms) {
      const end = now + ms;
      while (timers.size && Math.min(...[...timers.values()].map(timer => timer.time)) <= end) {
        await this.fireNextTimer();
      }
      now = end;
      await new Promise(setImmediate);
    }
  };
}

async function main() {
  const env = createEnvironment();
  const { element, run } = env;
  assert.equal(env.document.documentElement.classList.contains('controller-page'), false,
    'the local HTML hides the services portal link');
  for (const protocol of ['http:', 'https:']) {
    const device = createEnvironment({ location: { protocol, pathname: '/morse-playground' } });
    assert.equal(device.document.documentElement.classList.contains('controller-page'), true,
      'the controller route shows the services portal link');
    const standalone = createEnvironment({ location: { protocol, pathname: '/morse-playground.html' } });
    assert.equal(standalone.document.documentElement.classList.contains('controller-page'), false,
      'a served HTML file hides the portal link');
  }
  assert.equal(element('auto-speed').textContent, '15 WPM', 'fixed WPM is visible beside the exercise');
  const expectedCodes = {
    A: '.-', B: '-...', C: '-.-.', D: '-..', E: '.', F: '..-.', G: '--.', H: '....', I: '..',
    J: '.---', K: '-.-', L: '.-..', M: '--', N: '-.', O: '---', P: '.--.', Q: '--.-',
    R: '.-.', S: '...', T: '-', U: '..-', V: '...-', W: '.--', X: '-..-', Y: '-.--', Z: '--..',
    0: '-----', 1: '.----', 2: '..---', 3: '...--', 4: '....-', 5: '.....', 6: '-....',
    7: '--...', 8: '---..', 9: '----.', '.': '.-.-.-', ',': '--..--', '?': '..--..',
    "'": '.----.', '!': '-.-.--', '/': '-..-.', '(': '-.--.', ')': '-.--.-',
    '&': '.-...', ':': '---...', ';': '-.-.-.', '=': '-...-', '+': '.-.-.',
    '-': '-....-', '_': '..--.-', '"': '.-..-.', '$': '...-..-', '@': '.--.-.'
  };
  const reference = element('reference').children;
  assert.equal(reference.length, Object.keys(expectedCodes).length);
  for (const [character, code] of Object.entries(expectedCodes)) {
    const item = reference.find(entry => entry.children[0].textContent === character);
    assert.ok(item, `reference includes ${character}`);
    assert.equal(run(`MORSE[${JSON.stringify(character)}]`), code);
    assert.equal(item.children[1].className, 'morse-symbols');
    assert.equal(item.children[1].textContent, code.replace(/\./g, '·').replace(/-/g, '—'));
    assert.equal(item.attributes['aria-label'], `Play ${character} in Morse code`);
  }
  const referencePlayer = createEnvironment();
  referencePlayer.element('sound').checked = false;
  referencePlayer.element('send-light').checked = false;
  referencePlayer.element('wpm').value = '20';
  const referenceA = referencePlayer.element('reference').children.find(item => item.children[0].textContent === 'A');
  const referenceT = referencePlayer.element('reference').children.find(item => item.children[0].textContent === 'T');
  await referenceA.handlers.click();
  await referencePlayer.advance(0);
  assert.equal(referenceA.classList.contains('reference-playing'), true);
  assert.equal(referenceA.children[1].children[0].classList.contains('current-symbol'), true);
  await referencePlayer.advance(60);
  assert.equal(referenceA.children[1].children[0].classList.contains('current-symbol'), false,
    'the dot is highlighted for one unit, including when sound and the send light are off');
  await referencePlayer.advance(60);
  assert.equal(referenceA.children[1].children[1].classList.contains('current-symbol'), true);
  await referencePlayer.advance(179);
  assert.equal(referenceA.children[1].children[1].classList.contains('current-symbol'), true);
  await referencePlayer.advance(1);
  assert.equal(referenceA.children[1].children[1].classList.contains('current-symbol'), false);
  assert.equal(referenceA.classList.contains('reference-playing'), false,
    'the reference highlight is cleared when playback finishes');
  await referenceA.handlers.click();
  await referencePlayer.advance(0);
  await referenceT.handlers.click();
  await referencePlayer.advance(0);
  assert.equal(referenceA.classList.contains('reference-playing'), false);
  assert.equal(referenceA.children[1].children[0].classList.contains('current-symbol'), false);
  assert.equal(referenceT.children[1].children[0].classList.contains('current-symbol'), true,
    'selecting another character cancels the previous animation');
  referencePlayer.document.hidden = true;
  referencePlayer.listeners.visibilitychange();
  assert.equal(referenceT.classList.contains('reference-playing'), false);
  assert.equal(referencePlayer.timers.size, 0, 'hiding the page stops reference playback');

  const audibleReference = createEnvironment();
  audibleReference.element('send-light').checked = false;
  const audibleA = audibleReference.element('reference').children.find(item => item.children[0].textContent === 'A');
  await audibleA.handlers.click();
  assert.equal(audibleReference.audio().oscillator.frequency.value, 600);
  assert.equal(audibleReference.audio().events.length, 9, 'the reference uses the same tone timeline');
  await audibleReference.advance(80);
  assert.equal(audibleA.children[1].children[0].classList.contains('current-symbol'), true);
  audibleReference.element('message').value = 'E';
  await audibleReference.element('play').handlers.click();
  assert.equal(audibleA.classList.contains('reference-playing'), false,
    'starting another playback clears the reference highlight');
  assert.equal(audibleReference.audio().oscillator.frequency.value, 600);
  audibleReference.element('pause').handlers.click();
  assert.equal(audibleReference.element('play-status').textContent, 'Paused.');
  assert.equal(audibleReference.element('pause').textContent, 'Continue');
  const audibleT = audibleReference.element('reference').children.find(item => item.children[0].textContent === 'T');
  await audibleT.handlers.click();
  assert.equal(audibleReference.element('pause').disabled, true,
    'starting another playback clears a paused message');

  const unavailableReference = createEnvironment();
  unavailableReference.run('window.AudioContext = undefined; window.webkitAudioContext = undefined');
  const unavailableA = unavailableReference.element('reference').children.find(item => item.children[0].textContent === 'A');
  await unavailableA.handlers.click();
  await unavailableReference.advance(0);
  assert.equal(unavailableA.children[1].children[0].classList.contains('current-symbol'), true);
  assert.match(unavailableReference.element('reference-status').textContent, /Sound unavailable.*Showing the pattern/);
  await unavailableReference.advance(400);
  assert.equal(unavailableA.classList.contains('reference-playing'), false);
  assert.match(unavailableReference.element('reference-status').textContent, /Sound unavailable/,
    'the audio error remains visible after the visual playback');

  const failedTone = createEnvironment();
  failedTone.run(`window.AudioContext = class {
    constructor() { this.state = 'running'; }
    createOscillator() { throw new Error('Audio device failed'); }
  }`);
  const failedToneT = failedTone.element('reference').children.find(item => item.children[0].textContent === 'T');
  await failedToneT.handlers.click();
  await failedTone.advance(80);
  assert.equal(failedToneT.children[1].children[0].classList.contains('current-symbol'), true);
  assert.match(failedTone.element('reference-status').textContent, /Audio device failed/);
  await failedTone.advance(240);
  assert.equal(failedToneT.classList.contains('reference-playing'), false,
    'visual playback also completes if oscillator creation fails');

  const spacingStorage = new Map();
  const messageSpacing = createEnvironment({ storage: spacingStorage });
  messageSpacing.element('sound').checked = false;
  messageSpacing.element('wpm').value = '20';
  messageSpacing.element('message').value = 'AT E';
  assert.equal(messageSpacing.element('longer-pauses').checked, false);
  assert.equal(messageSpacing.element('pause-factor').value, '3');
  assert.equal(messageSpacing.element('pause-factor').disabled, true);
  messageSpacing.element('longer-pauses').checked = true;
  messageSpacing.element('longer-pauses').handlers.change();
  assert.equal(messageSpacing.element('pause-factor').disabled, false);
  assert.equal(createEnvironment({ storage: spacingStorage }).element('longer-pauses').checked, true,
    'the longer-pause setting is restored');
  await messageSpacing.element('play').handlers.click();
  assert.equal(messageSpacing.run("playback.timeline.events.map(event => event.start.toFixed(2)).join(',')"),
    '0.00,0.12,0.84,2.28', 'letter and word gaps are tripled');
  assert.equal(messageSpacing.run("playback.timeline.events.map(event => event.duration.toFixed(2)).join(',')"),
    '0.06,0.18,0.18,0.06', 'dots and dashes retain their selected speed');
  await messageSpacing.advance(300);
  messageSpacing.element('pause').handlers.click();
  await messageSpacing.advance(1000);
  assert.equal(messageSpacing.element('send-lamp').classList.contains('on'), false);
  messageSpacing.element('longer-pauses').checked = false;
  messageSpacing.element('longer-pauses').handlers.change();
  assert.equal(messageSpacing.element('pause-factor').disabled, true);
  messageSpacing.element('pause').handlers.click();
  await messageSpacing.advance(539);
  assert.equal(messageSpacing.run('playback.preview.currentCharacter'), 0);
  await messageSpacing.advance(1);
  assert.equal(messageSpacing.run('playback.preview.currentCharacter'), 1,
    'resuming preserves the remaining longer pause');
  await messageSpacing.element('play').handlers.click();
  assert.equal(messageSpacing.run("playback.timeline.events.map(event => event.start.toFixed(2)).join(',')"),
    '0.00,0.12,0.48,1.08', 'switching off restores standard spacing on the next send');
  assert.equal(createEnvironment({ storage: spacingStorage }).element('longer-pauses').checked, false);
  messageSpacing.element('longer-pauses').checked = true;
  messageSpacing.element('longer-pauses').handlers.change();
  for (const [factor, expected] of [['2', '0.00,0.12,0.66,1.68'], ['10', '0.00,0.12,2.10,6.48']]) {
    messageSpacing.element('pause-factor').value = factor;
    messageSpacing.element('pause-factor').handlers.change();
    await messageSpacing.element('play').handlers.click();
    assert.equal(messageSpacing.run("playback.timeline.events.map(event => event.start.toFixed(2)).join(',')"),
      expected, `${factor}× lengthens both letter and word gaps`);
  }
  const savedSpacing = createEnvironment({ storage: spacingStorage });
  assert.equal(savedSpacing.element('pause-factor').value, '10');
  assert.equal(savedSpacing.element('pause-factor').disabled, false);
  const invalidSpacing = createEnvironment({ storage: new Map([['morse-playground-pause-factor', '11']]) });
  assert.equal(invalidSpacing.element('pause-factor').value, '3');
  assert.match(invalidSpacing.element('settings-storage-status').textContent, /invalid/);
  const audibleSpacing = createEnvironment();
  audibleSpacing.element('wpm').value = '20';
  audibleSpacing.element('message').value = 'AT E';
  audibleSpacing.element('longer-pauses').checked = true;
  await audibleSpacing.element('play').handlers.click();
  assert.equal(audibleSpacing.audio().events.filter(event => event[0] === 'set' && event[1] === 0)
    .map(event => event[2].toFixed(2)).join(','),
  '10.00,10.08,10.20,10.92,12.36', 'sound uses the same extended timeline');

  const listeningDelay = createEnvironment();
  listeningDelay.element('sound').checked = false;
  listeningDelay.run("listeningCharacter = 'E'; checkListeningGuess('T'); checkListeningGuess('T'); checkListeningGuess('T')");
  assert.equal(listeningDelay.element('guess-status').textContent, 'The answer is E: ·');
  assert.equal(listeningDelay.element('listen-countdown').hidden, false);
  assert.equal(listeningDelay.element('listen-countdown-text').textContent, 'Next character in 4…');
  for (const seconds of [3, 2, 1]) {
    await listeningDelay.advance(1000);
    assert.equal(listeningDelay.element('listen-countdown-text').textContent, `Next character in ${seconds}…`);
  }
  await listeningDelay.advance(999);
  assert.equal(listeningDelay.element('guess-status').textContent, 'The answer is E: ·',
    'the answer remains visible for four seconds');
  await listeningDelay.advance(1);
  assert.notEqual(listeningDelay.run('listeningCharacter'), 'E',
    'the next character starts automatically');
  assert.equal(listeningDelay.element('listen-countdown').hidden, true);
  listeningDelay.run("listeningCharacter = 'E'; listeningFailures = 0; checkListeningGuess('T'); checkListeningGuess('T'); checkListeningGuess('T')");
  await listeningDelay.advance(1000);
  listeningDelay.element('listen-new').handlers.click();
  const skippedCharacter = listeningDelay.run('listeningCharacter');
  assert.equal(listeningDelay.element('listen-countdown').hidden, true);
  await listeningDelay.advance(4000);
  assert.equal(listeningDelay.run('listeningCharacter'), skippedCharacter,
    'manually starting a new character cancels the countdown');

  element('message').value = 'F. -';
  element('message').handlers.input();
  assert.equal(element('encoded').textContent, '··—· ·—·—·— / —····—');
  assert.equal(element('encoded').children[0].className, 'morse-symbols');
  assert.equal(element('encoded').children[1], ' ');
  run("targetCharacter = 'F'; keyed = '..-..'; finishAttempt()");
  assert.equal(element('last-result').textContent, 'F: Sent ··—··; expected ··—·');
  assert.equal(element('last-result').children[0], 'F: Sent ');
  assert.equal(element('last-result').children[1].className, 'morse-symbols morse-pattern');
  assert.equal(element('last-result').children[2], '; expected ');
  assert.equal(element('last-result').children[3].className, 'morse-symbols morse-pattern');
  run("targetCharacter = 'F'; keyed = '..-.'; finishAttempt()");
  assert.equal(element('last-result').textContent, 'F: Correct ··—·');
  assert.equal(element('last-result').children[1].className, 'morse-symbols morse-pattern');
  run("targetCharacter = 'J'; keyed = '.---.'; finishAttempt()");
  assert.equal(element('last-result').textContent, 'J: Sent ·———·; expected ·———');
  assert.equal(element('last-result').children[1].className, 'morse-symbols morse-pattern');
  assert.equal(element('last-result').children[3].className, 'morse-symbols morse-pattern');
  run("targetCharacter = '!'; keyed = ''; [...MORSE['!']].forEach(recordSymbol); recordSymbol('.')");
  assert.equal(run('keyed'), '-.-.--', 'input stays capped at six symbols');
  run('finishAttempt()');
  assert.equal(element('last-result').textContent, '!: Correct —·—·——',
    'a matching six-symbol character finishes after the character pause');
  run("targetCharacter = 'A'; keyed = ''; recordSymbol('.')");
  assert.equal(element('last-result').textContent, '!: Correct —·—·——',
    'a valid prefix is not finished early');
  run("recordSymbol('.')");
  assert.equal(element('last-result').textContent, '!: Correct —·—·——',
    'an impossible prefix stays in the current attempt until the character pause');
  assert.equal(run('targetCharacter'), 'A');
  assert.equal(run('keyed'), '..');
  run('finishAttempt()');
  assert.equal(element('last-result').textContent, 'A: Sent ··; expected ·—');
  element('last-result').textContent = '';
  assert.equal(run("encode('SOS 2 /').code"), '... --- ... / ..--- / -..-.');
  assert.equal(run("encode('A#').unsupported.join('')"), '#');
  assert.equal(run("makeTimeline('ET E', 20).events.map(e => e.start.toFixed(2)).join(',')"), '0.00,0.24,0.84');
  assert.equal(run("makeTimeline('ET E', 20).duration.toFixed(2)"), '0.90');
  element('message').value = 'SOS#';
  element('message').handlers.input();
  assert.match(element('play-status').textContent, /Unsupported characters: #/);
  await element('play').handlers.click();
  assert.equal(env.timers.size, 0);

  element('message').value = 'eT   E';
  element('wpm').value = '20';
  element('message').handlers.input();
  await element('play').handlers.click();
  assert.equal(env.audio().oscillator.frequency.value, 600);
  assert.equal(element('pause').disabled, false);
  assert.equal(element('pause').textContent, 'Pause');
  assert.equal(env.audio().events.length, 13);
  await env.advance(120);
  assert.equal(element('send-lamp').classList.contains('on'), true);
  assert.equal(element('listen-lamp').classList.contains('on'), false);
  assert.equal(run('playback.preview.currentCharacter'), 0);
  assert.equal(run('playback.preview.characters[0].textContent'), 'e');
  assert.equal(element('message-input').classList.contains('playing'), true);
  assert.equal(element('message-highlight').children.map(child => typeof child === 'string' ? child : child.textContent).join(''), 'eT   E');
  assert.equal(run('playback.preview.currentSymbol.textContent'), '·');
  assert.equal(run('playback.preview.codes[0].className'), 'morse-symbols');
  const firstOscillator = env.audio().oscillator;
  element('pause').handlers.click();
  assert.equal(element('play-status').textContent, 'Paused.');
  assert.equal(element('pause').textContent, 'Continue');
  assert.equal(element('send-lamp').classList.contains('on'), false);
  assert.equal(firstOscillator.stopped, true, 'pausing stops the current tone');
  assert.equal(env.timers.size, 0, 'pausing clears the scheduled playback callbacks');
  element('pause').handlers.click();
  assert.equal(element('play-status').textContent, 'Playing.');
  assert.equal(element('pause').textContent, 'Pause');
  assert.equal(element('send-lamp').classList.contains('on'), true,
    'continuing in the middle of a signal restores the light');
  await env.advance(99);
  assert.equal(element('send-lamp').classList.contains('on'), true);
  await env.advance(1);
  assert.equal(element('send-lamp').classList.contains('on'), false);
  await env.advance(179);
  assert.equal(element('send-lamp').classList.contains('on'), false);
  await env.advance(1);
  assert.equal(run('playback.preview.currentCharacter'), 1,
    'continuing reaches the next character at its original timeline position');
  assert.equal(run('playback.preview.currentSymbol.textContent'), '—');
  element('send-light').checked = false;
  element('send-light').handlers.change();
  assert.equal(element('send-lamp').classList.contains('on'), false);
  element('send-light').checked = true;
  element('send-light').handlers.change();
  assert.equal(element('send-lamp').classList.contains('on'), true);
  await env.advance(240);
  assert.equal(run('playback.preview.currentCharacter'), 1);
  assert.equal(run('playback.preview.currentSymbol.textContent'), '—');
  element('message').value = 'CHANGED';
  element('message').handlers.input();
  assert.equal(run('playback'), null, 'editing the message stops playback');
  assert.equal(env.timers.size, 0);
  assert.equal(element('send-lamp').classList.contains('on'), false);
  assert.equal(element('message-highlight').hidden, true);
  assert.equal(element('message-input').classList.contains('playing'), false);
  assert.equal(env.audio().oscillator.stopped, true);
  assert.equal(element('pause').disabled, true);

  element('sound').checked = false;
  assert.equal(element('show-pattern').checked, false);
  assert.equal(element('listen-pattern').hidden, true);
  element('listen-new').handlers.click();
  assert.equal(element('listen-repeat').disabled, false);
  await env.advance(0);
  assert.equal(element('listen-lamp').classList.contains('on'), true);
  assert.equal(element('send-lamp').classList.contains('on'), false);
  const character = run('listeningCharacter');
  assert.equal(element('listen-pattern').textContent, expectedCodes[character].replace(/\./g, '·').replace(/-/g, '—'));
  element('show-pattern').checked = true;
  element('show-pattern').handlers.change();
  assert.equal(element('listen-pattern').hidden, false);
  element('show-pattern').checked = false;
  element('show-pattern').handlers.change();
  assert.equal(element('listen-pattern').hidden, true);
  element('reveal').handlers.click();
  assert.equal(element('guess-status').textContent,
    `The answer is ${character}: ${expectedCodes[character].replace(/\./g, '·').replace(/-/g, '—')}`);
  assert.equal(element('guess-status').children[0], `The answer is ${character}: `);
  assert.equal(element('guess-status').children[1].className, 'morse-symbols morse-pattern');
  element('guess').value = character.toLowerCase();
  element('guess-form').handlers.submit({ preventDefault() {} });
  assert.match(element('guess-status').textContent, /Correct/);
  env.document.hidden = true;
  env.listeners.visibilitychange();
  assert.equal(env.timers.size, 0);
  assert.equal(element('listen-lamp').classList.contains('on'), false);
  assert.match(element('guess-status').textContent, /Correct/);
  env.document.hidden = false;
  run("targetCharacter = 'A'");
  const event = (key, code, target = element('page')) =>
    ({ key, code, target, repeat: false, preventDefault() { this.prevented = true; } });
  env.listeners.keydown(event(' ', 'Space'));
  assert.equal(element('key-lamp').classList.contains('on'), true);
  element('key-light').checked = false;
  element('key-light').handlers.change();
  assert.equal(element('key-lamp').classList.contains('on'), false);
  element('key-light').checked = true;
  element('key-light').handlers.change();
  assert.equal(element('key-lamp').classList.contains('on'), true);
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  await env.advance(100);
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(150);
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-code').textContent, '·—');
  assert.equal(element('key-code').children[0].className, 'morse-symbols');
  await env.advance(179);
  assert.equal(element('last-result').textContent, '');
  await env.advance(1);
  assert.equal(element('last-result').textContent, 'A: Correct ·—');
  assert.notEqual(run('targetCharacter'), 'A');
  run("targetCharacter = 'A'");
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-code').textContent, '·');
  assert.match(element('last-result').textContent, /^A: Correct/, 'previous result remains visible');
  run('resetKey()');
  assert.equal(element('key-code').textContent, 'No signals yet');
  const inTextField = event(' ', 'Space', { closest: () => ({}) });
  env.listeners.keydown(inTextField);
  assert.equal(inTextField.prevented, undefined);
  assert.equal(run('keyed'), '');

  element('sound').checked = false;
  element('key-light').checked = false;
  run("targetCharacter = 'A'");
  env.listeners.keydown(event(' ', 'Space'));
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-status').textContent, '');
  env.listeners.keydown(event(' ', 'Space'));
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-status').textContent, '', 'silent keying does not repeat a warning');
  run('resetKey()');
  element('sound').checked = false;
  element('key-light').checked = true;

  element('last-result').textContent = '';
  run("targetCharacter = 'E'");
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  await env.advance(60);
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  await env.advance(299);
  assert.equal(element('last-result').textContent, '',
    'an impossible prefix does not advance before the character pause');
  assert.equal(run('targetCharacter'), 'E');
  await env.advance(1);
  assert.equal(element('last-result').textContent, 'E: Sent ··; expected ·',
    'an incorrect entry is graded after the character pause');
  assert.equal(run('targetCharacter'), 'E', 'an incorrect entry keeps the same target for retry');
  assert.equal(run('keyed'), '', 'the failed attempt is cleared for retry');
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('last-result').textContent, 'E: Sent ··; expected ·',
    'the error remains visible while retrying');
  await env.advance(180);
  assert.equal(element('last-result').textContent, 'E: Correct ·');
  assert.notEqual(run('targetCharacter'), 'E', 'a correct retry advances to the next target');

  run("targetCharacter = 'A'");
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(150);
  env.listeners.keyup(event(' ', 'Space'));
  env.elapseWithoutTimers(301);
  env.listeners.keydown(event(' ', 'Space'));
  assert.equal(element('last-result').textContent, 'A: Sent —; expected ·—',
    'a delayed timer is settled before the next press');
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-code').textContent, '·', 'the next press is not lost');
  run('resetKey()');

  for (const [group, allowed] of [['starter', 'ETANIM'], ['numbers', '0123456789'], ['letters', 'ABCDEFGHIJKLMNOPQRSTUVWXYZ']]) {
    element('practice-group').value = group;
    element('practice-group').handlers.change();
    for (let i = 0; i < 20; i++) {
      assert.ok(allowed.includes(run('targetCharacter')));
      run('newKeyTarget()');
    }
  }
  element('practice-group').value = 'letters';
  element('practice-group').handlers.change();
  element('wpm').handlers.input();
  assert.match(element('straight-timing').textContent, /60 ms.*180 ms.*120 ms/);
  assert.equal(element('auto-speed').textContent, '20 WPM');

  element('wpm').value = '10';
  element('wpm').handlers.input();
  assert.equal(element('auto-speed').textContent, '10 WPM');
  element('last-result').textContent = '';
  run("targetCharacter = 'G'");
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(360);
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-code').textContent, '—', 'a 3-unit press is recognized as a dash at 10 WPM');
  await env.advance(479);
  assert.equal(element('last-result').textContent, '');
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(360);
  env.listeners.keyup(event(' ', 'Space'));
  assert.equal(element('key-code').textContent, '——');
  await env.advance(120);
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(120);
  env.listeners.keyup(event(' ', 'Space'));
  await env.advance(360);
  assert.equal(element('last-result').textContent, 'G: Correct ——·',
    'a slow multi-symbol character remains open while its pattern is incomplete');
  element('wpm').value = '20';
  element('wpm').handlers.input();

  const adaptiveFixed = createEnvironment();
  adaptiveFixed.element('sound').checked = false;
  adaptiveFixed.element('wpm').value = '10';
  adaptiveFixed.run("targetCharacter = 'G'");
  const fixedEvent = event(' ', 'Space', adaptiveFixed.element('page'));
  async function fixedPress(duration) {
    adaptiveFixed.listeners.keydown(fixedEvent);
    await adaptiveFixed.advance(duration);
    adaptiveFixed.listeners.keyup(fixedEvent);
  }
  await fixedPress(360);
  await adaptiveFixed.advance(480);
  await fixedPress(360);
  await adaptiveFixed.advance(720);
  await fixedPress(120);
  await adaptiveFixed.advance(360);
  assert.equal(adaptiveFixed.element('last-result').textContent, 'G: Correct ——·',
    'a valid prefix learns pauses longer than the initial fixed-mode grace period');

  element('key-mode').value = 'paddle';
  element('key-mode').handlers.change();
  element('wpm').value = '15';
  run("targetCharacter = '5'");
  env.listeners.keydown(event('y', 'KeyZ'));
  await env.advance(350);
  env.listeners.keyup(event('y', 'KeyZ'));
  await env.advance(200);
  assert.equal(element('key-code').textContent, '···');
  run('resetKey()');
  run("targetCharacter = 'R'");
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(20);
  env.listeners.keydown(event('x', 'KeyX'));
  await env.advance(460);
  env.listeners.keyup(event('z', 'KeyZ'));
  env.listeners.keyup(event('x', 'KeyX'));
  await env.advance(200);
  assert.equal(element('key-code').textContent, '·—·');
  run('resetKey()');
  run("targetCharacter = 'A'");
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(20);
  env.listeners.keydown(event('x', 'KeyX'));
  env.listeners.keyup(event('x', 'KeyX'));
  env.listeners.keyup(event('z', 'KeyZ'));
  await env.advance(299);
  assert.equal(element('key-code').textContent, '·', 'Iambic A adds no element when both paddles are released');
  run('resetKey()');
  run("targetCharacter = 'A'");
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(20);
  env.listeners.keydown(event('x', 'KeyX'));
  env.listeners.keyup(event('x', 'KeyX'));
  await env.advance(160);
  env.listeners.keyup(event('z', 'KeyZ'));
  await env.advance(350);
  assert.equal(element('key-code').textContent, '·—', 'brief opposite paddle press is remembered');
  run('resetKey()');
  run("targetCharacter = '5'");
  env.listeners.keydown(event('y', 'KeyZ'));
  await env.advance(20);
  env.listeners.keyup(event('y', 'KeyZ'));
  await env.advance(80);
  env.listeners.keydown(event('y', 'KeyZ'));
  env.listeners.keyup(event('y', 'KeyZ'));
  await env.advance(100);
  assert.equal(element('key-code').textContent, '··', 'a brief repeat in the gap is not lost');
  run('resetKey()');
  run("targetCharacter = 'E'");
  env.listeners.keydown(event('y', 'KeyZ'));
  await env.advance(10);
  env.listeners.keyup(event('y', 'KeyZ'));
  env.elapseWithoutTimers(400);
  env.listeners.keydown(event('y', 'KeyZ'));
  run("targetCharacter = 'A'");
  await new Promise(setImmediate);
  assert.equal(element('last-result').textContent, 'E: Correct ·',
    'a delayed paddle completion is graded before the next character');
  assert.equal(element('key-code').textContent, '·', 'the next paddle press is not lost');
  env.listeners.keyup(event('y', 'KeyZ'));
  run('resetKey()');
  element('last-result').textContent = '';
  run("targetCharacter = 'E'");
  env.listeners.keydown(event('y', 'KeyZ'));
  await env.advance(1200);
  assert.equal(run('targetCharacter'), 'E', 'holding a paddle keeps the current target');
  assert.equal(element('last-result').textContent, '');
  assert.equal(run('keyed').length, 6, 'paddle input is limited to six recorded symbols');
  env.listeners.keyup(event('y', 'KeyZ'));
  await env.advance(300);
  assert.equal(element('last-result').textContent, 'E: Sent ······; expected ·',
    'a capped incorrect entry is graded after the character pause');
  assert.equal(run('targetCharacter'), 'E', 'a held-key error keeps the same target');
  run('resetKey()');
  run("targetCharacter = 'A'");
  const mouse = button => ({ button, target: element('dot'), preventDefault() {} });
  element('key-surface').handlers.mousedown(mouse(0));
  element('key-surface').handlers.mousedown(mouse(2));
  await env.advance(200);
  env.listeners.mouseup(mouse(0));
  env.listeners.mouseup(mouse(2));
  await env.advance(300);
  assert.equal(element('key-code').textContent, '·—', 'both mouse buttons operate the paddles');
  run('resetKey()');
  run("targetCharacter = 'A'");
  const touch = (id, side) => ({ pointerType: 'touch', pointerId: id, target: element(side), preventDefault() {} });
  element('key-surface').handlers.pointerdown(touch(1, 'dot'));
  element('key-surface').handlers.pointerdown(touch(2, 'dash'));
  await env.advance(200);
  element('key-surface').handlers.pointerup(touch(1, 'dot'));
  element('key-surface').handlers.pointerup(touch(2, 'dash'));
  await env.advance(300);
  assert.equal(element('key-code').textContent, '·—', 'two touches operate both paddles');
  element('key-mode').value = 'straight';
  element('key-mode').handlers.change();
  element('key-surface').handlers.pointerdown(touch(3, 'straight'));
  await env.advance(20);
  element('key-surface').handlers.pointercancel(touch(3, 'straight'));
  assert.equal(element('key-code').textContent, 'No signals yet', 'cancelled touch is not recorded');
  assert.equal(element('key-lamp').classList.contains('on'), false);
  element('key-mode').value = 'paddle';
  element('key-mode').handlers.change();
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(10);
  env.document.hidden = true;
  env.listeners.visibilitychange();
  assert.equal(element('key-lamp').classList.contains('on'), false);
  assert.equal(run('paddleState'), null);
  assert.equal(env.timers.size, 0);

  element('send-light').checked = false;
  await element('play').handlers.click();
  assert.match(element('play-status').textContent, /Turn on sound or this light/);
  element('listen-light').checked = false;
  element('listen-new').handlers.click();
  assert.match(element('guess-status').textContent, /Turn on sound or this light/);

  const pending = createEnvironment({ suspendedAudio: true });
  pending.element('key-mode').value = 'paddle';
  pending.element('key-mode').handlers.change();
  pending.run("targetCharacter = 'A'");
  pending.listeners.keydown(event('z', 'KeyZ', pending.element('page')));
  pending.listeners.keydown(event('x', 'KeyX', pending.element('page')));
  pending.resumeAudio();
  await new Promise(setImmediate);
  assert.equal(pending.run('playback.feedbackId'), 'key-status');
  await pending.advance(200);
  assert.equal(pending.element('key-code').textContent, '·—');
  const cancelled = createEnvironment({ suspendedAudio: true });
  cancelled.element('key-mode').value = 'paddle';
  cancelled.element('key-mode').handlers.change();
  cancelled.listeners.keydown(event('z', 'KeyZ', cancelled.element('page')));
  cancelled.element('key-mode').value = 'straight';
  cancelled.element('key-mode').handlers.change();
  cancelled.resumeAudio();
  await new Promise(setImmediate);
  assert.equal(cancelled.run('playback'), null);
  assert.equal(cancelled.timers.size, 0);

  const restored = createEnvironment();
  restored.element('timing-mode').value = 'auto';
  restored.listeners['window-pageshow']();
  assert.equal(restored.element('target').textContent, 'R');
  assert.equal(restored.element('key-code').textContent, 'Measuring speed...');

  const automatic = createEnvironment({ timingMode: 'auto' });
  automatic.element('sound').checked = false;
  automatic.element('practice-group').value = 'numbers';
  automatic.element('practice-group').handlers.change();
  assert.equal(automatic.element('target').textContent, 'R');
  assert.equal(automatic.element('calibration-pattern').hidden, false);
  assert.equal(automatic.element('key-code').textContent, 'Measuring speed...');
  const autoEvent = event(' ', 'Space', automatic.element('page'));
  async function autoPress(duration) {
    automatic.listeners.keydown(autoEvent);
    await automatic.advance(duration);
    automatic.listeners.keyup(autoEvent);
  }
  for (const duration of [80, 80, 80, 240]) {
    await autoPress(duration);
    await automatic.advance(80);
  }
  assert.equal(automatic.element('key-code').textContent, 'Measuring speed...');
  assert.equal(automatic.element('last-result').textContent, '');
  await autoPress(80);
  assert.equal(automatic.element('auto-speed').textContent, '≈ 15 WPM');
  assert.equal(automatic.element('auto-speed').hidden, false);
  assert.equal(automatic.element('calibration-pattern').hidden, true);
  assert.ok('0123456789'.includes(automatic.element('target').textContent));
  assert.equal(automatic.element('last-result').textContent, '');
  automatic.run("targetCharacter = 'A'");
  await autoPress(80);
  await automatic.advance(80);
  await autoPress(240);
  await automatic.advance(240);
  assert.equal(automatic.element('last-result').textContent, 'A: Correct ·—');
  for (let i = 0; i < 40; i++) {
    automatic.run("targetCharacter = 'E'");
    await autoPress(120);
    if (i === 0) assert.equal(automatic.run('autoUnit'), 80,
      'Auto keeps one timing unit for the whole character');
    await automatic.advance(3 * automatic.run('autoUnit') + 1);
    if (i === 0) assert.equal(automatic.run('autoUnit'), 84,
      'Auto makes one small speed adjustment after a correct character');
    assert.equal(automatic.element('last-result').textContent, 'E: Correct ·');
  }
  assert.ok(Math.abs(automatic.run('1200 / autoUnit') - 10) < 0.1, 'speed follows slower keying');
  assert.equal(automatic.element('auto-speed').textContent, '≈ 10 WPM');
  for (let i = 0; i < 50; i++) {
    automatic.run("targetCharacter = 'E'");
    await autoPress(60);
    await automatic.advance(3 * automatic.run('autoUnit') + 1);
    assert.equal(automatic.element('last-result').textContent, 'E: Correct ·');
  }
  assert.ok(Math.abs(automatic.run('1200 / autoUnit') - 20) < 0.2, 'speed follows faster keying');
  assert.equal(automatic.element('auto-speed').textContent, '≈ 20 WPM');
  automatic.run("targetCharacter = 'E'");
  await autoPress(60);
  automatic.elapseWithoutTimers(3 * automatic.run('autoUnit') + 1);
  automatic.listeners.keydown(autoEvent);
  assert.equal(automatic.element('last-result').textContent, 'E: Correct ·',
    'a timely next character is settled before its first press');
  await automatic.advance(60);
  automatic.listeners.keyup(autoEvent);
  assert.equal(automatic.element('key-code').textContent, '·');
  automatic.element('timing-mode').value = 'fixed';
  automatic.element('timing-mode').handlers.change();
  assert.equal(automatic.element('calibration-pattern').hidden, true);
  assert.equal(automatic.element('auto-speed').hidden, false);
  assert.equal(automatic.element('auto-speed').textContent, '15 WPM');
  assert.match(automatic.element('straight-timing').textContent, /80 ms.*240 ms.*160 ms/);
  automatic.element('timing-mode').value = 'auto';
  automatic.element('timing-mode').handlers.change();
  assert.equal(automatic.element('target').textContent, 'R');
  assert.equal(automatic.element('key-code').textContent, 'Measuring speed...');
  automatic.element('key-mode').value = 'paddle';
  automatic.element('key-mode').handlers.change();
  assert.equal(automatic.element('timing-control').hidden, true);
  assert.ok('0123456789'.includes(automatic.element('target').textContent));
  automatic.element('key-mode').value = 'straight';
  automatic.element('key-mode').handlers.change();
  assert.equal(automatic.element('target').textContent, 'R');

  const calibrated = createEnvironment({ timingMode: 'auto' });
  calibrated.element('sound').checked = false;
  const calibrationEvent = event(' ', 'Space', calibrated.element('page'));
  for (const duration of [80, 80, 80, 120, 80]) {
    calibrated.listeners.keydown(calibrationEvent);
    await calibrated.advance(duration);
    calibrated.listeners.keyup(calibrationEvent);
    await calibrated.advance(320);
  }
  assert.equal(calibrated.run('autoUnit'), 80, 'Auto derives its unit from the calibration dots');
  assert.equal(calibrated.run('autoThresholdFactor'), 1.25,
    'Auto places its symbol boundary between the calibrated dot and dash');
  assert.equal(calibrated.run('interSymbolGap'), 320,
    "Auto learns the operator's symbol spacing during R calibration");
  calibrated.run("targetCharacter = 'T'");
  calibrated.listeners.keydown(calibrationEvent);
  await calibrated.advance(99);
  calibrated.listeners.keyup(calibrationEvent);
  await calibrated.advance(640);
  assert.equal(calibrated.element('last-result').textContent, 'T: Sent ·; expected —');
  assert.equal(calibrated.run('targetCharacter'), 'T', 'Auto keeps the target after a failed attempt');
  assert.equal(calibrated.run('autoUnit'), 80, 'a borderline misclassification does not alter Auto speed');
  calibrated.listeners.keydown(calibrationEvent);
  await calibrated.advance(110);
  calibrated.listeners.keyup(calibrationEvent);
  await calibrated.advance(240);
  assert.equal(calibrated.element('last-result').textContent, 'T: Correct —',
    'the same target can be retried after a borderline miss');
  assert.ok(calibrated.run('autoUnit') < 80 && calibrated.run('autoUnit') > 75,
    'a correctly recognized borderline signal gradually adjusts the speed');
  calibrated.run("targetCharacter = 'P'");
  for (const [index, duration] of [80, 110, 110, 80].entries()) {
    calibrated.listeners.keydown(calibrationEvent);
    await calibrated.advance(duration);
    calibrated.listeners.keyup(calibrationEvent);
    await calibrated.advance(index < 3 ? 550 : 240);
    if (index === 0) {
      assert.equal(calibrated.run('targetCharacter'), 'P',
        'Auto keeps a valid prefix open through a pause longer than five timing units');
    }
  }
  assert.equal(calibrated.element('last-result').textContent, 'P: Correct ·——·',
    'Auto accepts a complete character with dynamically learned symbol spacing');

  const shortDashes = createEnvironment({ timingMode: 'auto' });
  shortDashes.element('sound').checked = false;
  const shortDashEvent = event(' ', 'Space', shortDashes.element('page'));
  async function shortDashPress(duration) {
    shortDashes.listeners.keydown(shortDashEvent);
    await shortDashes.advance(duration);
    shortDashes.listeners.keyup(shortDashEvent);
  }
  for (const duration of [80, 120, 80]) {
    await shortDashPress(duration);
    await shortDashes.advance(80);
  }
  for (let i = 0; i < 10; i++) {
    shortDashes.run("targetCharacter = 'T'");
    await shortDashPress(120);
    await shortDashes.advance(241);
    assert.equal(shortDashes.element('last-result').textContent, 'T: Correct —');
  }
  assert.equal(shortDashes.run('autoUnit'), 80,
    'correct short dashes do not make Auto drift away from the calibrated dot speed');
  shortDashes.run("targetCharacter = 'E'");
  await shortDashPress(80);
  await shortDashes.advance(240);
  assert.equal(shortDashes.element('last-result').textContent, 'E: Correct ·');

  const recalibrating = createEnvironment({ timingMode: 'auto' });
  recalibrating.element('sound').checked = false;
  const recalibrationEvent = event(' ', 'Space', recalibrating.element('page'));
  async function recalibrationPress(duration) {
    recalibrating.listeners.keydown(recalibrationEvent);
    await recalibrating.advance(duration);
    recalibrating.listeners.keyup(recalibrationEvent);
  }
  for (const duration of [80, 240, 80]) {
    await recalibrationPress(duration);
    await recalibrating.advance(80);
  }
  recalibrating.run("targetCharacter = 'T'");
  for (let attempt = 0; attempt < 3; attempt++) {
    await recalibrationPress(120);
    await recalibrating.advance(401);
    assert.equal(recalibrating.element('last-result').textContent, 'T: Sent ·; expected —',
      'ambiguous attempts remain errors');
    assert.equal(recalibrating.run('targetCharacter'), attempt < 2 ? 'T' : 'R');
  }
  assert.match(recalibrating.element('key-status').textContent, /recalibrate.*Send R/);
  assert.equal(recalibrating.element('auto-speed').hidden, true);
  for (const duration of [40, 120, 40]) {
    await recalibrationPress(duration);
    if (recalibrating.run('autoUnit') === null) {
      assert.match(recalibrating.element('key-status').textContent, /recalibrate.*Send R/,
        'the recalibration instruction remains visible while sending R');
    }
    await recalibrating.advance(40);
  }
  assert.equal(recalibrating.run('targetCharacter'), 'T',
    'the original target is restored after recalibration');
  assert.equal(recalibrating.element('auto-speed').textContent, '≈ 30 WPM');
  await recalibrationPress(120);
  await recalibrating.advance(120);
  assert.equal(recalibrating.element('last-result').textContent, 'T: Correct —');
  recalibrating.run("targetCharacter = 'E'");
  for (let attempt = 0; attempt < 2; attempt++) {
    await recalibrationPress(120);
    await recalibrating.advance(201);
  }
  await recalibrationPress(40);
  await recalibrating.advance(120);
  assert.equal(recalibrating.element('last-result').textContent, 'E: Correct ·');
  recalibrating.run("targetCharacter = 'E'");
  await recalibrationPress(120);
  await recalibrating.advance(201);
  assert.equal(recalibrating.run('targetCharacter'), 'E',
    'a successful attempt resets the consecutive-error count');
  for (let attempt = 0; attempt < 2; attempt++) {
    await recalibrationPress(120);
    await recalibrating.advance(201);
  }
  assert.equal(recalibrating.run('targetCharacter'), 'R');
  recalibrating.element('practice-group').value = 'numbers';
  recalibrating.element('practice-group').handlers.change();
  for (const duration of [40, 120, 40]) {
    await recalibrationPress(duration);
    await recalibrating.advance(40);
  }
  assert.ok('0123456789'.includes(recalibrating.run('targetCharacter')),
    'changing the practice group cancels the saved retry target');

  const spacing = createEnvironment({ timingMode: 'auto' });
  spacing.element('sound').checked = false;
  const spacingEvent = event(' ', 'Space', spacing.element('page'));
  async function spacingPress(duration) {
    spacing.listeners.keydown(spacingEvent);
    await spacing.advance(duration);
    spacing.listeners.keyup(spacingEvent);
  }
  for (const [index, duration] of [80, 240, 80].entries()) {
    if (index) await spacing.advance(3000);
    await spacingPress(duration);
  }
  spacing.run("targetCharacter = 'A'");
  await spacingPress(80);
  await spacing.advance(639);
  assert.equal(spacing.element('last-result').textContent, '');
  await spacing.advance(1);
  assert.equal(spacing.element('last-result').textContent, 'A: Sent ·; expected ·—',
    'long pauses during calibration do not cause an unbounded character wait');
  spacing.run("targetCharacter = 'R'");
  spacing.element('last-result').textContent = '';
  await spacingPress(240);
  await spacing.advance(320);
  assert.equal(spacing.element('last-result').textContent, '',
    'a wrong first symbol still allows the learned inter-symbol pause');
  await spacingPress(240);
  await spacing.advance(320);
  await spacingPress(80);
  await spacing.advance(640);
  assert.equal(spacing.element('last-result').textContent, 'R: Sent ——·; expected ·—·',
    'the entire incorrect character is reported together');

  const adaptive = createEnvironment({ timingMode: 'auto' });
  adaptive.element('sound').checked = false;
  const adaptiveEvent = event(' ', 'Space', adaptive.element('page'));
  async function sendAdaptive(durations, gap, pause) {
    for (const [index, duration] of durations.entries()) {
      if (index) await adaptive.advance(gap);
      adaptive.listeners.keydown(adaptiveEvent);
      await adaptive.advance(duration);
      adaptive.listeners.keyup(adaptiveEvent);
    }
    if (pause) await adaptive.advance(pause);
  }
  await sendAdaptive([30, 45, 30], 30, 0);
  assert.equal(adaptive.run('autoUnit'), 30, 'the first recognizable R initializes even at 40 WPM');
  assert.equal(adaptive.run('autoThresholdFactor'), 1.25);
  assert.equal(adaptive.element('calibration-pattern').hidden, true);
  adaptive.run("targetCharacter = 'A'");
  await sendAdaptive([30, 90], 30, 90);
  assert.ok(adaptive.run('autoThresholdFactor') > 1.25,
    'a normal dash after an unusually short calibration dash adjusts the decision threshold');
  const previousUnit = adaptive.run('autoUnit');
  adaptive.run("targetCharacter = 'E'");
  await sendAdaptive([90], 30, 5 * previousUnit + 1);
  assert.equal(adaptive.element('last-result').textContent, 'E: Sent —; expected ·');
  assert.equal(adaptive.run('autoUnit'), previousUnit,
    'an ambiguous incorrect single signal does not train the timing');

  const ambiguousCalibration = createEnvironment({ timingMode: 'auto' });
  ambiguousCalibration.element('sound').checked = false;
  const ambiguousEvent = event(' ', 'Space', ambiguousCalibration.element('page'));
  for (const duration of [40, 90, 80]) {
    ambiguousCalibration.listeners.keydown(ambiguousEvent);
    await ambiguousCalibration.advance(duration);
    ambiguousCalibration.listeners.keyup(ambiguousEvent);
    await ambiguousCalibration.advance(40);
  }
  assert.equal(ambiguousCalibration.run('autoUnit'), null,
    'calibration waits if the resulting threshold would classify a calibration dot as a dash');

  const recovery = createEnvironment({ timingMode: 'auto' });
  recovery.element('sound').checked = false;
  const recoveryEvent = event(' ', 'Space', recovery.element('page'));
  async function recoveryPress(duration) {
    recovery.listeners.keydown(recoveryEvent);
    await recovery.advance(duration);
    recovery.listeners.keyup(recoveryEvent);
  }
  for (const duration of [40, 120, 40]) {
    await recoveryPress(duration);
    await recovery.advance(40);
  }
  recovery.run("targetCharacter = 'R'");
  for (const [index, duration] of [40, 120, 120].entries()) {
    if (index) await recovery.advance(40);
    await recoveryPress(duration);
  }
  await recovery.advance(201);
  assert.equal(recovery.element('last-result').textContent, 'R: Sent ·——; expected ·—·');
  assert.equal(recovery.run('autoUnit'), 40,
    'a mixed pattern inconsistent with the target does not train the timing');
  for (const [index, duration] of [80, 240, 80].entries()) {
    if (index) await recovery.advance(80);
    await recoveryPress(duration);
  }
  await recovery.advance(5 * 40 + 1);
  assert.equal(recovery.element('last-result').textContent, 'R: Sent ———; expected ·—·',
    'a misclassified pattern remains an error');
  assert.ok(recovery.run('autoUnit') > 40 && recovery.run('autoUnit') <= 44,
    'a complete, clearly separated mixed pattern gently corrects an initial speed estimate');
  for (let attempt = 0; attempt < 12 && recovery.run("targetCharacter === 'R'"); attempt++) {
    for (const [index, duration] of [80, 240, 80].entries()) {
      if (index) await recovery.advance(80);
      await recoveryPress(duration);
    }
    await recovery.advance(8 * recovery.run('autoUnit') + 1);
  }
  assert.equal(recovery.element('last-result').textContent, 'R: Correct ·—·',
    'Auto recovers from a substantially different starting speed');

  const faster = createEnvironment({ timingMode: 'auto' });
  faster.element('sound').checked = false;
  const fasterEvent = event(' ', 'Space', faster.element('page'));
  async function fasterPress(duration) {
    faster.listeners.keydown(fasterEvent);
    await faster.advance(duration);
    faster.listeners.keyup(fasterEvent);
  }
  for (const duration of [80, 240, 80]) {
    await fasterPress(duration);
    await faster.advance(80);
  }
  faster.run("targetCharacter = 'R'");
  for (let attempt = 0; attempt < 12 && faster.run("targetCharacter === 'R'"); attempt++) {
    for (const [index, duration] of [40, 120, 40].entries()) {
      if (index) await faster.advance(40);
      await fasterPress(duration);
    }
    await faster.advance(8 * faster.run('autoUnit') + 1);
  }
  assert.equal(faster.element('last-result').textContent, 'R: Correct ·—·',
    'Auto also recovers when the operator speeds up substantially');

  const storage = new Map();
  const visibility = createEnvironment({ storage });
  assert.equal(visibility.element('message-code').open, true, 'message code starts expanded');
  visibility.element('message-code').handlers.toggle();
  assert.equal(storage.has('morse-playground-message-code'), false,
    'the initial details event does not save an unchanged setting');
  visibility.element('message-code').open = false;
  visibility.element('message-code').handlers.toggle();
  assert.equal(storage.get('morse-playground-message-code'), 'false');
  const hiddenCode = createEnvironment({ storage });
  assert.equal(hiddenCode.element('message-code').open, false, 'collapsed state is restored');
  hiddenCode.element('message-code').handlers.toggle();
  assert.equal(storage.get('morse-playground-message-code'), 'false',
    'the initial toggle after restoring does not overwrite the saved state');
  hiddenCode.element('message-code').open = true;
  hiddenCode.element('message-code').handlers.toggle();
  assert.equal(createEnvironment({ storage }).element('message-code').open, true,
    'reopening the message code is also saved');
  const invalidVisibility = createEnvironment({ storage: new Map([['morse-playground-message-code', 'invalid']]) });
  invalidVisibility.element('message-code').handlers.toggle();
  assert.equal(invalidVisibility.element('message-code').open, true);
  assert.match(invalidVisibility.element('settings-storage-status').textContent, /invalid/,
    'an initial toggle does not hide an invalid visibility setting');
  const preference = createEnvironment({ storage });
  preference.element('timing-mode').value = 'auto';
  preference.element('timing-mode').handlers.change();
  const restarted = createEnvironment({ storage });
  assert.equal(restarted.element('timing-mode').value, 'auto');
  assert.equal(restarted.element('target').textContent, 'R');
  assert.equal(restarted.element('key-code').textContent, 'Measuring speed...');
  assert.equal(restarted.run('autoUnit'), null);
  const blockedStorage = createEnvironment({ storageError: 'SecurityError' });
  assert.equal(blockedStorage.element('settings-storage-status').hidden, false);
  assert.match(blockedStorage.element('settings-storage-status').textContent, /cannot be loaded or saved/);
  blockedStorage.element('timing-mode').value = 'auto';
  blockedStorage.element('timing-mode').handlers.change();
  assert.equal(blockedStorage.element('target').textContent, 'R');
  assert.equal(blockedStorage.element('settings-storage-status').hidden, false);
  const invalidPreference = createEnvironment({ storage: new Map([['morse-playground-timing', 'invalid']]) });
  assert.equal(invalidPreference.element('timing-mode').value, 'fixed');
  assert.equal(invalidPreference.element('settings-storage-status').hidden, false);

  const allSettings = new Map();
  const settings = createEnvironment({ storage: allSettings });
  settings.element('wpm').value = '27';
  settings.element('wpm').handlers.input();
  for (const id of ['sound', 'send-light', 'listen-light', 'key-light']) {
    settings.element(id).checked = false;
    settings.element(id).handlers.change();
  }
  settings.element('show-pattern').checked = true;
  settings.element('show-pattern').handlers.change();
  for (const [id, value] of [['practice-group', 'numbers'], ['key-mode', 'paddle'], ['timing-mode', 'auto']]) {
    settings.element(id).value = value;
    settings.element(id).handlers.change();
  }
  const reloaded = createEnvironment({ storage: allSettings });
  assert.equal(reloaded.element('wpm').value, '27');
  assert.equal(reloaded.element('speed').textContent, '27');
  for (const id of ['sound', 'send-light', 'listen-light', 'key-light']) {
    assert.equal(reloaded.element(id).checked, false, `${id} is restored`);
  }
  assert.equal(reloaded.element('show-pattern').checked, true);
  assert.equal(reloaded.element('listen-pattern').hidden, false);
  assert.equal(reloaded.element('practice-group').value, 'numbers');
  assert.ok('0123456789'.includes(reloaded.element('target').textContent));
  assert.equal(reloaded.element('key-mode').value, 'paddle');
  assert.equal(reloaded.element('straight').hidden, true);
  assert.equal(reloaded.element('dot').hidden, false);
  assert.equal(reloaded.element('timing-mode').value, 'auto');
  reloaded.element('key-mode').value = 'straight';
  reloaded.element('key-mode').handlers.change();
  assert.equal(reloaded.element('target').textContent, 'R', 'auto timing recalibrates after reload');

  const malformed = createEnvironment({ storage: new Map([
    ['morse-playground-wpm', '300'], ['morse-playground-sound', 'no'],
    ['morse-playground-practice-group', 'unknown'], ['morse-playground-key-mode', 'unknown'],
    ['morse-playground-show-pattern', 'true']
  ]) });
  assert.equal(malformed.element('wpm').value, '15');
  assert.equal(malformed.element('sound').checked, true);
  assert.equal(malformed.element('practice-group').value, 'letters');
  assert.equal(malformed.element('key-mode').value, 'straight');
  assert.equal(malformed.element('show-pattern').checked, true);
  assert.match(malformed.element('settings-storage-status').textContent, /invalid/);
  malformed.element('show-pattern').handlers.change();
  assert.match(malformed.element('settings-storage-status').textContent, /invalid/,
    'saving another setting does not hide an invalid setting warning');

  const failingWrites = new Map();
  failingWrites.set = () => { throw Object.assign(new Error('Storage full'), { name: 'QuotaExceededError' }); };
  const fullStorage = createEnvironment({ storage: failingWrites });
  fullStorage.element('sound').checked = false;
  fullStorage.element('sound').handlers.change();
  assert.equal(fullStorage.element('sound').checked, false);
  assert.match(fullStorage.element('settings-storage-status').textContent, /cannot be loaded or saved/);

  const touching = createEnvironment({ timingMode: 'auto' });
  touching.element('sound').checked = false;
  const autoTouch = id => ({ pointerType: 'touch', pointerId: id, target: touching.element('straight'), preventDefault() {} });
  touching.element('key-surface').handlers.pointerdown(autoTouch(1));
  await touching.advance(80);
  touching.element('key-surface').handlers.pointerup(autoTouch(1));
  touching.element('key-surface').handlers.pointerdown(autoTouch(2));
  await touching.advance(80);
  touching.element('key-surface').handlers.pointercancel(autoTouch(2));
  assert.equal(touching.run('autoSamples.length'), 0, 'interrupted input discards the partial measurement');
  for (const [index, duration] of [80, 240, 80].entries()) {
    touching.element('key-surface').handlers.pointerdown(autoTouch(index + 3));
    await touching.advance(duration);
    touching.element('key-surface').handlers.pointerup(autoTouch(index + 3));
    await touching.advance(80);
  }
  assert.equal(touching.element('auto-speed').textContent, '≈ 15 WPM');

  for (const unit of [20, 40, 80, 240]) {
    const practice = createEnvironment({ timingMode: 'auto' });
    practice.element('sound').checked = false;
    const key = event(' ', 'Space', practice.element('page'));
    async function press(duration) {
      practice.listeners.keydown(key);
      await practice.advance(duration);
      practice.listeners.keyup(key);
    }
    for (const duration of [unit, 3 * unit, unit]) {
      await press(duration);
      await practice.advance(unit);
    }
    for (const [index, target] of [...'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'].entries()) {
      const code = expectedCodes[target];
      practice.run(`targetCharacter = '${target}'`);
      for (let j = 0; j < code.length; j++) {
        const variation = (index + j) % 2 ? 0.9 : 1.1;
        await press(unit * (code[j] === '.' ? 1 : 3) * variation);
        if (j + 1 < code.length) await practice.advance(unit);
      }
      await practice.advance(3 * practice.run('autoUnit') + 1);
      const displayed = code.replace(/\./g, '·').replace(/-/g, '—');
      assert.equal(practice.element('last-result').textContent, `${target}: Correct ${displayed}`,
        `${target} at approximately ${1200 / unit} WPM`);
    }
  }

  const session = createEnvironment();
  session.element('sound').checked = false;
  session.element('wpm').value = '30';
  for (let i = 0; i < 100; i++) {
    const target = session.run('targetCharacter');
    const code = session.run(`MORSE['${target}']`);
    for (let j = 0; j < code.length; j++) {
      session.listeners.keydown(event(' ', 'Space', session.element('page')));
      await session.advance(code[j] === '.' ? 40 : 120);
      session.listeners.keyup(event(' ', 'Space', session.element('page')));
      if (j + 1 < code.length) await session.advance(40);
    }
    await session.advance(120);
    assert.equal(session.element('last-result').textContent,
      `${target}: Correct ${code.replace(/\./g, '·').replace(/-/g, '—')}`);
  }
  assert.equal(session.timers.size, 0, 'a long session leaves no pending timers');
  console.log('Morse Playground tests passed.');
}

main().catch(error => { console.error(error); process.exitCode = 1; });
