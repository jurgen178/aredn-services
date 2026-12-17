const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const root = path.join(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'morse-playground.html'), 'utf8');
const header = fs.readFileSync(path.join(root, 'MorsePlaygroundPage.h'), 'utf8');
assert.equal(header.split('R"AREDN_MORSE(')[1].split(')AREDN_MORSE";')[0], html,
  'Regenerate MorsePlaygroundPage.h from the standalone HTML');
assert.match(fs.readFileSync(path.join(root, 'aredn-services.ino'), 'utf8'), /server\.on\("\/morse-playground", HTTP_GET/);
assert.match(fs.readFileSync(path.join(root, 'ServicePage.h'), 'utf8'), /href="\/morse-playground"/);
assert.doesNotMatch(fs.readFileSync(path.join(root, 'ToolsPage.h'), 'utf8'), /href="\/morse-playground"/);

function createEnvironment({ suspendedAudio = false, timingMode = 'fixed', storage = new Map(), storageError = null } = {}) {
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
        id, value: '', checked: false, disabled: false, hidden: false, handlers: {}, children: [],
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
  element('key-mode').value = 'straight';
  element('timing-mode').value = timingMode;
  element('practice-group').value = 'letters';
  element('listen-pattern').hidden = true;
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
    hidden: false, getElementById: element, createElement: () => makeElement(''),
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
    document, window: { AudioContext, localStorage, addEventListener(type, fn) { listeners[`window-${type}`] = fn; } },
    performance: { now: () => now },
    setTimeout(fn, delay) { const id = ++nextTimer; timers.set(id, { fn, time: now + delay }); return id; },
    clearTimeout(id) { timers.delete(id); }, console
  });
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
  }
  element('message').value = 'F. -';
  element('message').handlers.input();
  assert.equal(element('encoded').textContent, '··—· ·—·—·— / —····—');
  assert.equal(element('encoded').children[0].className, 'morse-symbols');
  assert.equal(element('encoded').children[1], ' ');
  run("targetCharacter = 'F'; keyed = '..-..'; finishAttempt()");
  assert.equal(element('last-result').textContent, 'F: Sent [··—··]; expected [··—·]');
  assert.equal(element('last-result').children[0], 'F: Sent [');
  assert.equal(element('last-result').children[1].className, 'morse-symbols');
  assert.equal(element('last-result').children[2], ']; expected [');
  assert.equal(element('last-result').children[3].className, 'morse-symbols');
  run("targetCharacter = 'F'; keyed = '..-.'; finishAttempt()");
  assert.equal(element('last-result').textContent, 'F: Correct (··—·)');
  run("targetCharacter = 'J'; keyed = '.---.'; finishAttempt()");
  assert.equal(element('last-result').textContent, 'J: Sent [·———·]; expected [·———]');
  assert.equal(element('last-result').children[1].className, 'morse-symbols');
  assert.equal(element('last-result').children[3].className, 'morse-symbols');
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
  assert.equal(element('stop').disabled, false);
  assert.equal(env.audio().events.length, 13);
  await env.advance(80);
  assert.equal(element('send-lamp').classList.contains('on'), true);
  assert.equal(element('listen-lamp').classList.contains('on'), false);
  assert.equal(run('playback.preview.currentCharacter'), 0);
  assert.equal(run('playback.preview.characters[0].textContent'), 'e');
  assert.equal(element('message-input').classList.contains('playing'), true);
  assert.equal(element('message-highlight').children.map(child => typeof child === 'string' ? child : child.textContent).join(''), 'eT   E');
  assert.equal(run('playback.preview.currentSymbol.textContent'), '·');
  assert.equal(run('playback.preview.codes[0].className'), 'morse-symbols');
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
  assert.equal(element('stop').disabled, true);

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
    `The answer is ${character}: [${expectedCodes[character].replace(/\./g, '·').replace(/-/g, '—')}]`);
  assert.equal(element('guess-status').children[0], `The answer is ${character}: [`);
  assert.equal(element('guess-status').children[1].className, 'morse-symbols');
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
  assert.equal(element('last-result').textContent, 'A: Correct (·—)');
  assert.notEqual(run('targetCharacter'), 'A');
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

  run("targetCharacter = 'E'");
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  await env.advance(60);
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(50);
  env.listeners.keyup(event(' ', 'Space'));
  await env.advance(180);
  assert.equal(element('last-result').textContent, 'E: Sent [··]; expected [·]',
    'a matching prefix is not graded before the character pause');
  assert.notEqual(run('targetCharacter'), 'E', 'an incorrect entry advances automatically');

  run("targetCharacter = 'A'");
  env.listeners.keydown(event(' ', 'Space'));
  await env.advance(150);
  env.listeners.keyup(event(' ', 'Space'));
  env.elapseWithoutTimers(181);
  env.listeners.keydown(event(' ', 'Space'));
  assert.equal(element('last-result').textContent, 'A: Sent [—]; expected [·—]',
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

  element('key-mode').value = 'paddle';
  element('key-mode').handlers.change();
  element('wpm').value = '15';
  env.listeners.keydown(event('y', 'KeyZ'));
  await env.advance(350);
  env.listeners.keyup(event('y', 'KeyZ'));
  await env.advance(200);
  assert.equal(element('key-code').textContent, '···');
  run('resetKey()');
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(20);
  env.listeners.keydown(event('x', 'KeyX'));
  await env.advance(460);
  env.listeners.keyup(event('z', 'KeyZ'));
  env.listeners.keyup(event('x', 'KeyX'));
  await env.advance(200);
  assert.equal(element('key-code').textContent, '·—·');
  run('resetKey()');
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(20);
  env.listeners.keydown(event('x', 'KeyX'));
  env.listeners.keyup(event('x', 'KeyX'));
  env.listeners.keyup(event('z', 'KeyZ'));
  await env.advance(299);
  assert.equal(element('key-code').textContent, '·', 'Iambic A adds no element when both paddles are released');
  run('resetKey()');
  env.listeners.keydown(event('z', 'KeyZ'));
  await env.advance(20);
  env.listeners.keydown(event('x', 'KeyX'));
  env.listeners.keyup(event('x', 'KeyX'));
  await env.advance(160);
  env.listeners.keyup(event('z', 'KeyZ'));
  await env.advance(350);
  assert.equal(element('key-code').textContent, '·—', 'brief opposite paddle press is remembered');
  run('resetKey()');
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
  await new Promise(setImmediate);
  assert.equal(element('last-result').textContent, 'E: Correct (·)',
    'a delayed paddle completion is graded before the next character');
  assert.equal(element('key-code').textContent, '·', 'the next paddle press is not lost');
  env.listeners.keyup(event('y', 'KeyZ'));
  run('resetKey()');
  run("targetCharacter = 'E'");
  env.listeners.keydown(event('y', 'KeyZ'));
  await env.advance(1200);
  assert.equal(run('targetCharacter'), 'E', 'holding a paddle never advances the target');
  assert.ok(run('keyOverflow'), 'long input is bounded without interrupting the paddle');
  env.listeners.keyup(event('y', 'KeyZ'));
  await env.advance(400);
  assert.equal(element('last-result').textContent, 'E: Sent [······] (+ more); expected [·]');
  run('resetKey()');
  const mouse = button => ({ button, target: element('dot'), preventDefault() {} });
  element('key-surface').handlers.mousedown(mouse(0));
  element('key-surface').handlers.mousedown(mouse(2));
  await env.advance(200);
  env.listeners.mouseup(mouse(0));
  env.listeners.mouseup(mouse(2));
  await env.advance(300);
  assert.equal(element('key-code').textContent, '·—', 'both mouse buttons operate the paddles');
  run('resetKey()');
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
  assert.equal(automatic.element('last-result').textContent, 'A: Correct (·—)');
  for (let i = 0; i < 20; i++) {
    automatic.run("targetCharacter = 'E'");
    await autoPress(120);
    await automatic.advance(3 * automatic.run('autoUnit') + 1);
    assert.equal(automatic.element('last-result').textContent, 'E: Correct (·)');
  }
  assert.ok(Math.abs(automatic.run('1200 / autoUnit') - 10) < 0.1, 'speed follows slower keying');
  assert.equal(automatic.element('auto-speed').textContent, '≈ 10 WPM');
  for (let i = 0; i < 25; i++) {
    automatic.run("targetCharacter = 'E'");
    await autoPress(60);
    await automatic.advance(3 * automatic.run('autoUnit') + 1);
    assert.equal(automatic.element('last-result').textContent, 'E: Correct (·)');
  }
  assert.ok(Math.abs(automatic.run('1200 / autoUnit') - 20) < 0.2, 'speed follows faster keying');
  assert.equal(automatic.element('auto-speed').textContent, '≈ 20 WPM');
  automatic.run("targetCharacter = 'E'");
  await autoPress(60);
  automatic.elapseWithoutTimers(2.5 * automatic.run('autoUnit'));
  automatic.listeners.keydown(autoEvent);
  assert.equal(automatic.element('last-result').textContent, 'E: Correct (·)',
    'a timely next character is settled before its first press');
  await automatic.advance(60);
  automatic.listeners.keyup(autoEvent);
  assert.equal(automatic.element('key-code').textContent, '·');
  automatic.element('timing-mode').value = 'fixed';
  automatic.element('timing-mode').handlers.change();
  assert.equal(automatic.element('calibration-pattern').hidden, true);
  assert.equal(automatic.element('auto-speed').hidden, true);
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

  const storage = new Map();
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

  for (const unit of [40, 80, 240]) {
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
      assert.equal(practice.element('last-result').textContent, `${target}: Correct (${displayed})`,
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
      `${target}: Correct (${code.replace(/\./g, '·').replace(/-/g, '—')})`);
  }
  assert.equal(session.timers.size, 0, 'a long session leaves no pending timers');
  console.log('Morse Playground tests passed.');
}

main().catch(error => { console.error(error); process.exitCode = 1; });
