const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

function element() {
  return {
    hidden: false,
    textContent: '',
    style: { setProperty(name, value) { this[name] = value; } },
    classList: { toggle() {} },
    addEventListener() {},
    setAttribute() {},
    querySelector() { return element(); }
  };
}

function elapsedTimeFormatter(source, label) {
  const functionSource = source.match(/function formatElapsedTime\(totalSeconds\) \{[\s\S]*?\n    \}/);
  assert.ok(functionSource, `${label} must define formatElapsedTime`);
  const context = vm.createContext({});
  vm.runInContext(functionSource[0], context);
  return totalSeconds => vm.runInContext(`formatElapsedTime(${totalSeconds})`, context);
}

function testMapLabelLayout(source) {
  const functionSource = source.match(/function layoutMapLabels\(\) \{[\s\S]*?\n    \}/);
  assert.ok(functionSource, 'camera page must define layoutMapLabels');
  const errors = [];
  const makeElement = () => ({
    style: {},
    attributes: {},
    setAttribute(name, value) { this.attributes[name] = value; }
  });
  const line = makeElement();
  const badge = makeElement();
  const marker = makeElement();
  const label = Object.assign(makeElement(), {
    textWidth: 20,
    getComputedTextLength() { return this.textWidth * parseFloat(this.style.fontSize) / 2; },
    getBBox() {
      const width = this.getComputedTextLength();
      const anchor = this.attributes['text-anchor'];
      const offset = anchor === 'start' ? 0 : anchor === 'end' ? width : width / 2;
      return { x: Number(this.attributes.x) - offset + 0.3, y: 20, width, height: 10 };
    }
  });
  const children = {
    '.map-place-line': line,
    '.map-place-badge': badge,
    '.map-place-dot': marker,
    '.map-place-text': label
  };
  const place = {
    dataset: { pointX: '10', pointY: '25', labelX: '50', labelY: '25' },
    querySelector(selector) { return children[selector]; }
  };
  const mapLabels = {
    viewBox: { baseVal: { x: 0, y: 0, width: 100, height: 75 } },
    getBoundingClientRect() { return { width: 100 }; },
    querySelectorAll() { return [place]; }
  };
  const context = vm.createContext({
    mapLabels,
    cameraCrop: { left: 0, top: 0, width: 100, height: 75 },
    getComputedStyle() { return { fontSize: '2px' }; },
    console: { error(message) { errors.push(message); } }
  });
  vm.runInContext(functionSource[0], context);
  const layout = () => vm.runInContext('layoutMapLabels()', context);
  const lineEnd = () => [line.attributes.x2, line.attributes.y2];
  const near = (actual, expected) => assert.ok(Math.abs(actual - expected) < 1e-9,
    `expected ${actual} to be near ${expected}`);

  layout();
  near(lineEnd()[0], 39.9);
  assert.equal(lineEnd()[1], 25, 'unspecified line side uses the nearest edge');
  place.dataset.lineSide = 'right';
  layout();
  near(lineEnd()[0], 50);
  near(badge.attributes.x + badge.attributes.width, 50);
  assert.equal(lineEnd()[1], 25, 'right selects the right edge');
  place.dataset.lineSide = 'left';
  place.dataset.pointX = '90';
  layout();
  near(lineEnd()[0], 50);
  near(badge.attributes.x, 50);
  assert.equal(lineEnd()[1], 25, 'left overrides the nearest edge');
  place.dataset.lineSide = 'middle';
  place.dataset.pointY = '10';
  layout();
  assert.deepEqual(lineEnd(), [50, 19.75], 'middle selects the top edge when the point is above');
  place.dataset.pointY = '50';
  layout();
  assert.deepEqual(lineEnd(), [50, 30.25], 'middle selects the bottom edge when the point is below');

  place.dataset.lineSide = 'invalid';
  layout();
  assert.match(errors[0], /Invalid map label line side: invalid/);
  place.dataset.labelX = '5';
  label.textWidth = 200;
  delete place.dataset.lineSide;
  layout();
  assert.equal(label.attributes['text-anchor'], 'start');
  assert.ok(parseFloat(label.style.fontSize) < 2, 'oversized labels still shrink to fit');

  place.dataset.lineSide = 'left';
  place.dataset.labelX = '80';
  layout();
  near(badge.attributes.x, 80);
  near(lineEnd()[0], 80);
  assert.ok(badge.attributes.x + badge.attributes.width <= 100,
    'explicitly anchored labels still shrink to fit');
  layout();
  near(badge.attributes.x, 80);
}

async function main() {
  const source = fs.readFileSync(path.join(__dirname, '..', 'CameraPage.h'), 'utf8');
  const setupSource = fs.readFileSync(path.join(__dirname, '..', 'CameraSetupPage.h'), 'utf8');
  testMapLabelLayout(source);
  const formatters = [
    elapsedTimeFormatter(source, 'camera page'),
    elapsedTimeFormatter(setupSource, 'camera setup page')
  ];
  for (const formatElapsedTime of formatters) {
    assert.equal(formatElapsedTime(59), '59 s');
    assert.equal(formatElapsedTime(23 * 60 * 60), '23 h 00 min 00 s');
    assert.equal(formatElapsedTime(24 * 60 * 60), '1 d 0 h 00 min 00 s');
    assert.equal(formatElapsedTime(26 * 60 * 60 + 3 * 60 + 4), '1 d 2 h 03 min 04 s');
    assert.equal(formatElapsedTime(89 * 60 * 60 + 21 * 60 + 21), '3 d 17 h 21 min 21 s');
  }
  const script = source.match(/<script>([\s\S]*?)<\/script>/)[1];
  const elements = new Map();
  const documentListeners = new Map();
  const document = {
    hidden: false,
    visibilityState: 'visible',
    fullscreenEnabled: false,
    addEventListener(type, listener) { documentListeners.set(type, listener); },
    getElementById(id) {
      if (!elements.has(id)) elements.set(id, element());
      return elements.get(id);
    }
  };
  let statusRequests = 0;
  let imageRequests = 0;
  let statusFails = false;
  let imageResponseFactory = null;
  let nextTimerId = 0;
  let fakeNow = Date.now();
  const timers = new Map();
  const logs = [];
  let imageWidth = 2560;
  let imageHeight = 1920;
  let finishImage;
  let image = new Promise(resolve => { finishImage = resolve; });
  const status = {
    status: 'available', error: 'none', http_status: 200,
    image_available: true, version: 1, age_seconds: 1,
    refresh_seconds: 30, capture_epoch: 0,
    resolution_level: 0, last_fetch_ms: 1000, last_fetch_bytes: 100,
    download_timeout_ms: 20000
  };
  const context = vm.createContext({
    document,
    window: {
      setTimeout(callback, delay) {
        const id = ++nextTimerId;
        timers.set(id, { callback, delay });
        return id;
      },
      clearTimeout(id) { timers.delete(id); },
      setInterval() {},
      addEventListener() {}
    },
    navigator: { onLine: true },
    console: { log(message) { logs.push(message); }, error() {} },
    Date: class extends Date { static now() { return fakeNow; } },
    AbortController, URLSearchParams, Blob,
    URL: { createObjectURL() { return 'blob:test'; }, revokeObjectURL() {} },
    Image: class {
      constructor() { this.naturalWidth = imageWidth; this.naturalHeight = imageHeight; }
      set src(value) { queueMicrotask(() => this.onload()); }
    },
    fetch: async url => {
      if (url === '/api/time/sync') return { ok: true };
      if (url === '/camera/api/status') {
        statusRequests++;
        if (statusFails) throw new TypeError('Status unavailable');
        return { ok: true, json: async () => ({ ...status }) };
      }
      if (url.startsWith('/camera/image.jpg')) {
        imageRequests++;
        if (imageResponseFactory) return imageResponseFactory();
        return { ok: true, blob: () => image };
      }
      throw new Error(`Unexpected request: ${url}`);
    }
  });
  vm.runInContext(script, context);
  assert.equal(
    elements.get('cameraFrame').style['--camera-crop-ratio'],
    String(vm.runInContext('cameraCrop.width / cameraCrop.height', context)),
    'the initial camera frame ratio must follow the configured crop'
  );
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(statusRequests, 1);
  assert.equal(imageRequests, 1);
  assert.doesNotMatch(elements.get('cameraStatus').textContent, /\(\d+x\d+\)/);
  assert.match(elements.get('cameraStatus').textContent, /Loading new image\./,
    'show image loading while the previous image is still fresh');

  status.version = 2;
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(statusRequests, 1, 'status polling must be throttled while the image is downloading');
  fakeNow += 31000;
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(statusRequests, 2, 'status must still be polled during a long download');
  assert.equal(imageRequests, 1, 'only one image request may run at a time');

  finishImage({ type: 'image/jpeg', size: 100 });
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(vm.runInContext('currentVersion', context), 1);
  assert.equal(elements.get('cameraImage').hidden, false);
  assert.match(elements.get('cameraStatus').  textContent, /\(2560x1920\)/);
  imageWidth = 896;
  imageHeight = 672;
  image = new Promise(resolve => { finishImage = resolve; });
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(statusRequests, 3);
  assert.equal(imageRequests, 2, 'a newer version must be requested after the first download');
  assert.match(elements.get('cameraStatus').textContent, /\(2560x1920\)/,
    'the displayed resolution must remain unchanged while the new image loads');
  assert.match(elements.get('cameraStatus').textContent, /Loading new image\./,
    'show the loading message during a normal refresh');
  finishImage({ type: 'image/jpeg', size: 100 });
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(vm.runInContext('currentVersion', context), 2);
  assert.match(elements.get('cameraStatus').textContent, /\(896x672\)/);
  assert.equal(elements.get('captureDate').textContent, 'Controller time unavailable');
  status.capture_epoch = 1735689600;
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(imageRequests, 2, 'an unchanged version must not be downloaded again');
  assert.equal(elements.get('captureDate').textContent, '1 Jan 2025');
  assert.equal(elements.get('captureTime').textContent, '00:00:00');

  image = new Promise(resolve => { finishImage = resolve; });
  status.version = 3;
  status.capture_epoch = 1735776000;
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(imageRequests, 3);
  assert.equal(elements.get('captureDate').textContent, '1 Jan 2025',
    'a newer status must not change the date of the currently displayed image');
  fakeNow += 31000;
  status.image_available = false;
  status.status = 'not_configured';
  status.version = 4;
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(vm.runInContext('cameraActivity', context), '');
  assert.equal(vm.runInContext('currentVersion', context), 4);
  assert.doesNotMatch(elements.get('cameraStatus').textContent, /\(\d+x\d+\)/);
  finishImage({ type: 'image/jpeg', size: 100 });
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(vm.runInContext('currentVersion', context), 4,
    'a superseded image must not replace the unavailable status');

  const partialResponse = () => {
    let reads = 0;
    return {
      ok: true,
      headers: { get(name) {
        return name === 'Content-Length' ? '500' : name === 'Content-Type' ? 'image/jpeg' : null;
      } },
      body: { getReader() { return {
        async read() {
          if (reads++ === 0) return { done: false, value: new Uint8Array(100) };
          throw new TypeError('Connection closed before the full response');
        }
      }; } }
    };
  };
  const runTimer = delay => {
    const entry = [...timers.entries()].find(([, timer]) => timer.delay === delay);
    assert.ok(entry, `expected a ${delay} ms retry timer`);
    timers.delete(entry[0]);
    entry[1].callback();
  };
  imageResponseFactory = partialResponse;
  status.image_available = true;
  status.status = 'available';
  status.version = 5;
  await vm.runInContext('refreshCameraStatus()', context);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 4);
  assert.ok(logs.some(message => message.includes('received 100/500 bytes')));
  assert.equal(vm.runInContext('currentVersion', context), 4,
    'a truncated image must not replace the displayed version');

  statusFails = true;
  await vm.runInContext('refreshCameraStatus()', context);
  runTimer(2000);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 5, 'image retry must not depend on a successful status request');
  imageResponseFactory = () => {
    let reads = 0;
    return {
      ok: true,
      headers: { get(name) {
        return name === 'Content-Length' ? '500' : name === 'Content-Type' ? 'image/jpeg' : null;
      } },
      body: { getReader() { return {
        async read() {
          return reads++ === 0
            ? { done: false, value: new Uint8Array(100) }
            : { done: true };
        }
      }; } }
    };
  };
  runTimer(4000);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 6);
  assert.equal(vm.runInContext('currentVersion', context), 4,
    'a response shorter than Content-Length must not replace the displayed image');
  assert.ok(logs.some(message => message.includes('Incomplete image: received 100 of 500 bytes')));
  imageResponseFactory = () => {
    let reads = 0;
    return {
      ok: true,
      headers: { get(name) {
        return name === 'Content-Length' ? '100' : name === 'Content-Type' ? 'image/jpeg' : null;
      } },
      body: { getReader() { return {
        async read() {
          return reads++ === 0
            ? { done: false, value: new Uint8Array(100) }
            : { done: true };
        }
      }; } }
    };
  };
  imageWidth = 640;
  imageHeight = 480;
  runTimer(8000);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 7);
  assert.equal(vm.runInContext('currentVersion', context), 5);
  assert.match(elements.get('cameraStatus').textContent, /\(640x480\)/);
  assert.equal(vm.runInContext('imageRetryDelayMs', context), 2000);

  statusFails = false;
  imageResponseFactory = partialResponse;
  status.version = 6;
  await vm.runInContext('refreshCameraStatus()', context);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 8);
  await vm.runInContext('refreshCameraStatus()', context);
  assert.equal(imageRequests, 8, 'the same failed version must wait for the retry timer');
  assert.match(vm.runInContext('cameraActivity', context), /could not be loaded; retrying/,
    'the retry notice must survive status polls while a retry is pending');
  imageResponseFactory = () => {
    let reads = 0;
    return {
      ok: true,
      headers: { get(name) {
        return name === 'Content-Length' ? '100' : name === 'Content-Type' ? 'image/jpeg' : null;
      } },
      body: { getReader() { return {
        async read() {
          return reads++ === 0
            ? { done: false, value: new Uint8Array(100) }
            : { done: true };
        }
      }; } }
    };
  };
  status.version = 7;
  await vm.runInContext('refreshCameraStatus()', context);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 9, 'a newer version must not wait for the retry backoff');
  assert.equal(vm.runInContext('currentVersion', context), 7);
  assert.equal(vm.runInContext('imageRetryDelayMs', context), 2000);

  imageResponseFactory = partialResponse;
  status.version = 8;
  await vm.runInContext('refreshCameraStatus()', context);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 10);
  document.hidden = true;
  document.visibilityState = 'hidden';
  documentListeners.get('visibilitychange')();
  assert.equal(vm.runInContext('imageRetryTimer', context), null);
  statusFails = true;
  document.hidden = false;
  document.visibilityState = 'visible';
  documentListeners.get('visibilitychange')();
  await new Promise(resolve => setImmediate(resolve));
  imageResponseFactory = () => ({
    ok: true, blob: async () => new Blob(['image'], { type: 'image/jpeg' })
  });
  runTimer(2000);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(imageRequests, 11, 'image retry resumes even when the status request fails');
  assert.equal(vm.runInContext('currentVersion', context), 8);
  console.log('camera page tests passed');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
