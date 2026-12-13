const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const source = fs.readFileSync(path.join(__dirname, '..', 'BoardPage.h'), 'utf8');
const adminControls = source.match(/<div id="adminControls"[^>]*hidden[^>]*>([\s\S]*?)<\/div>/);
assert.ok(adminControls && /id="exportButton"/.test(adminControls[1]),
  'the export button is inside the initially hidden admin controls');
const fullScript = source.match(/<script>([\s\S]*?)<\/script>/)[1];
const startup = fullScript.lastIndexOf('    refreshAdminState();');
assert.ok(startup > 0, 'board startup exists');
const script = fullScript.slice(0, startup);

function makeElement(tag) {
  const element = {
    tag, children: [], handlers: {}, value: '', hidden: false, disabled: false,
    _src: '', srcWrites: 0,
    get src() { return this._src; },
    set src(value) { this._src = value; this.srcWrites++; },
    textContent: '', files: [], selectionStart: 0, selectionEnd: 0,
    className: '',
    append(...children) { this.children.push(...children); },
    replaceWith(node) { this.replacement = node; },
    replaceChildren(...children) { this.children = children; },
    querySelectorAll(selector) {
      return selector === 'button'
        ? this.children.flatMap(child => child.children.filter(item => item.tag === 'button'))
        : [];
    },
    addEventListener(type, handler) { this.handlers[type] = handler; },
    dispatchEvent(event) { if (this.handlers[event.type]) this.handlers[event.type](event); },
    click() { this.clicked = true; },
    remove() { this.removed = true; },
    setRangeText(text, start, end) {
      this.value = this.value.slice(0, start) + text + this.value.slice(end);
      this.selectionStart = this.selectionEnd = start + text.length;
    },
    setAttribute(name, value) { this[name] = value; }, getAttribute(name) { return this[name]; },
    removeAttribute(name) {
      if (name === 'src') this._src = '';
      else delete this[name];
    }, focus() {},
    showModal() { this.open = true; }, close() { this.open = false; },
    getContext() { return { fillRect() {}, drawImage() {} }; },
    toBlob(callback) { callback(new Blob(['jpeg'], { type: 'image/jpeg' })); }
  };
  element.classList = {
    add(name) { element.className = [...new Set(`${element.className} ${name}`.trim().split(/\s+/))].join(' '); },
    remove(name) { element.className = element.className.split(/\s+/).filter(item => item !== name).join(' '); },
    toggle() {}
  };
  return element;
}

async function main() {
  const elements = new Map();
  const element = id => {
    if (!elements.has(id)) elements.set(id, makeElement(id));
    return elements.get(id);
  };
  element('attachmentControls').hidden = true;
  const requests = [];
  let mounted = false;
  let confirmResize = true;
  let nextId = 0;
  let overrideFetch = null;
  let decodeFailure = false;
  const loaders = [];
  const timers = [];
  let nextTimerId = 0;
  const probeTimeouts = [];
  const body = makeElement('body');
  const revokedUrls = [];
  const downloadBlobs = [];
  const context = vm.createContext({
    document: {
      getElementById: element,
      createElement: makeElement,
      createTextNode: text => ({ tag: '#text', textContent: text }),
      createDocumentFragment: () => makeElement('#fragment'),
      addEventListener() {}, body
    },
    window: {
      confirm: () => confirmResize,
      setTimeout(fn, ms) {
        if (ms === 8000) { probeTimeouts.push(fn); return 0; }
        fn.timerId = ++nextTimerId;
        timers.push(fn);
        return fn.timerId;
      },
      clearTimeout(id) {
        const index = timers.findIndex(timer => timer.timerId === id);
        if (index >= 0) timers.splice(index, 1);
      }
    },
    AbortController,
    Image: function () { const image = makeElement('img'); loaders.push(image); return image; },
    crypto: { getRandomValues(bytes) { bytes.fill(++nextId); return bytes; } },
    createImageBitmap: async () => {
      if (decodeFailure) throw new Error('decode failed');
      return { width: 2000, height: 1000, close() {} };
    },
    fetch: async (url, options) => {
      requests.push({ url, options });
      if (overrideFetch) return overrideFetch(url, options);
      if (url.endsWith('/attachments/status'))
        return { ok: true, json: async () => ({ mounted_at_startup: mounted, available: mounted }) };
      return { ok: true, status: 201, json: async () => ({ uploaded: true }) };
    },
    console, Blob, Uint8Array, TextEncoder, URLSearchParams, Date, Math,
    URL: {
      createObjectURL: blob => { downloadBlobs.push(blob); return 'blob:download'; },
      revokeObjectURL: url => revokedUrls.push(url)
    },
    Event: class { constructor(type) { this.type = type; } },
    performance: { now: () => 0 }
  });
  vm.runInContext(script, context);
  const run = text => vm.runInContext(text, context);
  run('setAdminState(true)');
  assert.equal(element('adminControls').hidden, false, 'sign-in shows the export controls');
  run('setAdminState(false)');
  assert.equal(element('adminControls').hidden, true, 'sign-out hides the export controls');
  await run('refreshAttachmentAvailability()');
  assert.equal(element('attachmentControls').hidden, true, 'no card hides attachment controls');
  mounted = true;
  await run('refreshAttachmentAvailability()');
  assert.equal(element('attachmentControls').hidden, false);
  assert.equal(element('emptyState').textContent, 'Loading messages...',
    'the page does not claim the board is empty before its first successful read');

  let boardReadAttempts = 0;
  overrideFetch = async url => {
    if (!url.includes('/messages?')) throw new Error(`unexpected request: ${url}`);
    if (++boardReadAttempts === 1)
      return { ok: false, status: 503, json: async () => ({ error: 'board_busy' }) };
    return {
      ok: true, status: 200,
      json: async () => ({
        r: 1, b: 'test-boot', f: false, v: true, s: 'client', e: 1796939062,
        p: [], h: false, c: 0, u: 0, z: 100
      })
    };
  };
  const pendingBoardRead = run('refreshMessages("full")');
  await new Promise(setImmediate);
  assert.equal(boardReadAttempts, 1);
  assert.match(element('feedInfo').textContent, /board is busy; waiting/i);
  assert.match(element('emptyState').textContent, /board is busy; waiting/i);
  assert.doesNotMatch(element('emptyState').textContent, /no messages yet/i);
  assert.equal(timers.length, 1, 'a busy first board read remains pending for retry');
  timers.pop()();
  await pendingBoardRead;
  assert.equal(boardReadAttempts, 2);
  assert.equal(element('emptyState').textContent, 'No messages yet. Post the first one.',
    'the empty message appears only after a successful response confirms zero messages');
  overrideFetch = null;

  const input = element('attachmentFiles');
  input.files = [{ name: 'photo.png', type: 'image/png', size: 2 * 1024 * 1024 }];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 1);
  assert.equal(run('selectedAttachments[0].file.type'), 'image/jpeg');
  assert.equal(run('selectedAttachments[0].preview.size'), 4);
  const id = run('selectedAttachments[0].id');
  const row = element('attachmentList').children[0];
  row.children[1].handlers.click();
  assert.match(element('messageText').value, new RegExp(`!\\[photo.jpg\\]\\(attachment:${id}\\)`));
  assert.equal(run('textWithAttachments()'), element('messageText').value);
  await run('uploadAttachments()');
  assert.equal(requests.filter(request => request.url.includes('/upload?')).length, 2);
  await run('uploadAttachments()');
  assert.equal(requests.filter(request => request.url.includes('/upload?')).length, 2,
    'successful uploads are not repeated on retry');

  const fragment = run(`renderMarkdown("![photo](attachment:${id})", 1)`);
  const button = fragment.children[0].children[0].children[0];
  assert.equal(button.tag, 'button');
  assert.equal(button.title, "Expand 'photo'");
  assert.match(button.children[0].src, /preview=1/);
  assert.equal(new URL(button.children[0].src, 'http://localhost').searchParams.get('name'),
    'photo-preview.jpg');
  assert.equal(fragment.children[0].children.length, 1, 'images do not have a separate download link');
  assert.equal(button['aria-expanded'], 'false');
  const loadingStatus = fragment.children[0].children[0].children[1];
  assert.equal(loadingStatus.role, 'status');
  button.handlers.click();
  assert.equal(button.title, "Cancel loading 'photo'");
  assert.equal(button.children[0], loaders[0], 'the loading original is visible immediately');
  assert.match(button.children[0].src, /image=1/);
  assert.equal(button['aria-expanded'], 'true');
  assert.match(button.className, /expanded/);
  assert.equal(button['aria-busy'], 'true');
  assert.match(button.className, /\bloading\b/);
  assert.equal(loadingStatus.textContent, 'Loading image...');
  assert.match(loaders[0].src, /image=1/);
  assert.equal(new URL(loaders[0].src, 'http://localhost').searchParams.get('name'), 'photo');
  loaders[0].handlers.load();
  assert.equal(button.title, "Collapse 'photo'");
  assert.match(button.children[0].src, /image=1/);
  assert.equal(new URL(button.children[0].src, 'http://localhost').searchParams.get('name'), 'photo');
  assert.equal(button['aria-expanded'], 'true');
  assert.match(button.className, /expanded/);
  assert.doesNotMatch(button.className, /\bloading\b/);
  assert.equal(button['aria-busy'], undefined);
  assert.equal(loadingStatus.textContent, '');
  const refreshed = run(`renderMarkdown("![photo](attachment:${id})", 1)`).children[0].children[0].children[0];
  assert.match(refreshed.children[0].src, /image=1/, 'expanded image stays open on refresh');
  const otherMessage = run(`renderMarkdown("![photo](attachment:${id})", 2)`).children[0].children[0].children[0];
  assert.match(otherMessage.children[0].src, /preview=1/, 'other messages remain collapsed');
  refreshed.handlers.click();
  assert.match(refreshed.children[0].src, /preview=1/);
  assert.equal(refreshed['aria-expanded'], 'false');
  assert.equal(refreshed.children[0].alt, 'photo');
  const broken = run(`renderMarkdown("![gone](attachment:${id})", 3)`).children[0].children[0];
  overrideFetch = async () => ({ status: 404 });
  await broken.children[0].children[0].handlers.error();
  assert.equal(broken.replacement.className, 'attachment-unavailable');
  assert.equal(broken.replacement.textContent, '📎 gone (unavailable)');
  const corruptId = 'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb';
  const corrupt = run(`renderMarkdown("![corrupt](attachment:${corruptId})", 7)`).children[0].children[0];
  let probeSignal;
  let probeBodyRead = false;
  overrideFetch = async (url, options) => {
    probeSignal = options.signal;
    return {
      ok: true, status: 200,
      blob: async () => { probeBodyRead = true; return new Blob(['corrupt']); }
    };
  };
  const corruptImage = corrupt.children[0].children[0];
  for (let attempt = 1; attempt < 5; attempt++) {
    await corruptImage.handlers.error();
    assert.equal(corrupt.replacement, undefined, 'an image that still fails is retried first');
    assert.equal(probeSignal.aborted, true, 'the probe request is aborted after reading the status');
    timers.shift()();
  }
  await corruptImage.handlers.error();
  assert.equal(probeBodyRead, false, 'the probe never downloads the file');
  assert.equal(corrupt.replacement.textContent, '📎 corrupt (unavailable)');
  assert.equal(run(`renderMarkdown("![corrupt](attachment:${corruptId})", 7)`)
    .children[0].children[0].textContent, '📎 corrupt (unavailable)',
  'rerender does not retry corrupt data');
  assert.equal(timers.length, 0, 'invalid image data is not retried indefinitely');
  const valid = run(`renderMarkdown("![valid](attachment:${id})", 6)`).children[0].children[0];
  await valid.children[0].children[0].handlers.error();
  assert.equal(valid.replacement, undefined, 'a reachable image is retried');
  timers.shift()();

  const unreachable = run(`renderMarkdown("![unreachable](attachment:${id})", 14)`).children[0].children[0];
  const unreachableImage = unreachable.children[0].children[0];
  overrideFetch = async (url, options) => new Promise((resolve, reject) => {
    options.signal.addEventListener('abort', () => reject(new Error('aborted')));
  });
  const stalled = unreachableImage.handlers.error();
  await new Promise(setImmediate);
  probeTimeouts.pop()();
  await stalled;
  assert.equal(unreachable.replacement, undefined, 'a stalled probe times out and is retried');
  assert.equal(timers.length, 1);
  timers.shift()();
  overrideFetch = async () => { throw new Error('offline'); };
  for (let attempt = 2; attempt < 20; attempt++) {
    await unreachableImage.handlers.error();
    assert.equal(unreachable.replacement, undefined, 'transient failures keep retrying');
    timers.shift()();
  }
  await unreachableImage.handlers.error();
  assert.equal(unreachable.replacement.textContent, '📎 unreachable (unavailable)',
    'an unreachable image stops retrying');
  assert.equal(timers.length, 0);
  assert.equal(run(`invalidAttachmentImages.has('${id}:preview')`), false,
    'unreachable images are not remembered as invalid');
  overrideFetch = async () => ({ status: 503, text: async () => 'SD storage busy' });
  const busy = run(`renderMarkdown("![busy](attachment:${id})", 8)`).children[0].children[0];
  const busyImage = busy.children[0].children[0];
  const writes = busyImage.srcWrites;
  await busyImage.handlers.error();
  assert.equal(busy.replacement, undefined, 'busy storage is not reported as missing');
  assert.match(busyImage.alt, /retrying/);
  timers.shift()();
  assert.equal(busyImage.srcWrites, writes + 1, 'busy image is retried automatically');
  await busyImage.handlers.error();
  run('renderMessages([])');
  timers.shift()();
  assert.equal(busyImage.srcWrites, writes + 1, 'old images are not retried after rerender');
  overrideFetch = null;
  const collapsed = run(`renderMarkdown("![photo](attachment:${id})", 1)`).children[0].children[0].children[0];
  assert.match(collapsed.children[0].src, /preview=1/, 'collapsed state survives refresh');
  const fileFragment = run(`renderMarkdown("[notes.pdf](attachment:${id})")`);
  const fileLink = fileFragment.children[0].children[0];
  const fileCancel = fileFragment.children[0].children[1];
  assert.equal(fileCancel.hidden, true);
  assert.equal(fileLink.tag, 'a');
  assert.match(fileLink.href, /\/attachments\/file\?id=/);
  assert.equal(fileLink.download, 'notes.pdf');
  assert.equal(new URL(fileLink.href, 'http://localhost').searchParams.get('name'), 'notes.pdf');

  const sizedImage = run(`renderMarkdown("![photo](attachment:${id})", 1, [{
    id: '${id}', size: 1500, previewSize: 256
  }])`);
  assert.equal(sizedImage.children[0].children[0].className, 'attachment-image');
  assert.equal(sizedImage.children[0].children[0].children[0].tag, 'button');
  assert.equal(sizedImage.children[0].children[0].children[1].textContent,
    'preview: 256 B · original: 1.5 KB');
  const sizedFile = run(`renderMarkdown("[notes.pdf](attachment:${id})", '', [{
    id: '${id}', size: 4096
  }])`);
  assert.equal(sizedFile.children[0].children[0].textContent, 'notes.pdf (4.1 KB)');

  run(`renderMessages([{
    i: 17, t: 0, u: 'N0CALL', m: '![photo](attachment:${id})', p: 'green',
    a: [{ id: '${id}', size: 1500, previewSize: 256 }]
  }])`);
  assert.equal(element('messageList').children[0].children[1]
    .children[0].children[0].children[0].children[1].textContent,
  'preview: 256 B · original: 1.5 KB');

  const unicodeImage = run(`renderMarkdown("![München & See.png](attachment:${id})", 4)`)
    .children[0].children[0].children[0];
  assert.equal(new URL(unicodeImage.children[0].src, 'http://localhost').searchParams.get('name'),
    'München & See-preview.jpg');
  unicodeImage.handlers.click();
  assert.equal(new URL(loaders[1].src, 'http://localhost').searchParams.get('name'),
    'München & See.png');
  loaders[1].handlers.load();
  assert.equal(new URL(unicodeImage.children[0].src, 'http://localhost').searchParams.get('name'),
    'München & See.png');

  const expandingContainer = run(`renderMarkdown("![retry](attachment:${id})", 11)`)
    .children[0].children[0];
  const expanding = expandingContainer.children[0];
  expanding.handlers.click();
  const fullImage = loaders[2];
  overrideFetch = async () => ({ status: 503, text: async () => 'SD storage busy' });
  const fullWrites = fullImage.srcWrites;
  await fullImage.handlers.error();
  assert.equal(expanding.title, "Waiting to load 'retry'");
  assert.equal(expanding['aria-busy'], 'true');
  assert.match(expanding.className, /\bloading\b/);
  assert.equal(expandingContainer.children[1].textContent, 'Waiting to load image; retrying...');
  assert.equal(expanding.children[0], fullImage, 'the original remains visible during a retry');
  timers.shift()();
  assert.equal(fullImage.srcWrites, fullWrites + 1);
  fullImage.handlers.load();
  assert.equal(expanding['aria-expanded'], 'true');
  assert.match(expanding.children[0].src, /image=1/);

  const cancelledContainer = run(`renderMarkdown("![cancel](attachment:${id})", 12)`)
    .children[0].children[0];
  const cancelled = cancelledContainer.children[0];
  cancelled.handlers.click();
  const cancelledLoader = loaders[3];
  await cancelledLoader.handlers.error();
  const cancelledWrites = cancelledLoader.srcWrites;
  cancelled.handlers.click();
  assert.equal(cancelledLoader.src, '', 'collapse stops the original download');
  timers.shift()();
  assert.equal(cancelledLoader.srcWrites, cancelledWrites, 'collapse cancels the original retry');
  assert.equal(cancelled['aria-busy'], undefined);
  assert.doesNotMatch(cancelled.className, /\bloading\b/);
  assert.equal(cancelledContainer.children[1].textContent, '');
  cancelledLoader.handlers.load();
  assert.match(cancelled.children[0].src, /preview=1/, 'a late load does not reopen a cancelled image');

  const unavailableContainer = run(`renderMarkdown("![missing](attachment:${id})", 14)`)
    .children[0].children[0];
  const unavailableButton = unavailableContainer.children[0];
  unavailableButton.handlers.click();
  overrideFetch = async () => ({ status: 404 });
  await loaders.at(-1).handlers.error();
  assert.equal(unavailableButton['aria-busy'], undefined);
  assert.doesNotMatch(unavailableButton.className, /\bloading\b/);
  assert.equal(unavailableButton['aria-expanded'], 'false');
  assert.match(unavailableButton.children[0].src, /preview=1/, 'unavailable original restores the preview');
  assert.equal(unavailableButton.title, "Original 'missing' unavailable");
  assert.equal(unavailableContainer.children[1].textContent, "Original 'missing' unavailable");

  const message = `[{ i: 18, t: 0, u: 'N0CALL', m: '![refresh](attachment:${id})', p: 'green',
    a: [{ id: '${id}', size: 2000000, previewSize: 256 }] }]`;
  run(`renderMessages(${message})`);
  const firstContainer = element('messageList').children[0].children[1].children[0].children[0].children[0];
  firstContainer.children[0].handlers.click();
  const oldLoader = loaders.at(-1);
  const loaderCount = loaders.length;
  run(`renderMessages(${message})`);
  const newContainer = element('messageList').children[0].children[1].children[0].children[0].children[0];
  const newButton = newContainer.children[0];
  assert.equal(newButton.children[0], oldLoader, 'refresh keeps the loading original visible');
  assert.match(newButton.className, /\bloading\b/);
  assert.equal(newButton['aria-expanded'], 'true');
  assert.equal(newContainer.children[2].textContent, 'Loading image...');
  assert.equal(loaders.length, loaderCount, 'refresh keeps the original download');
  run(`renderMessages(${message})`);
  oldLoader.handlers.load();
  const latestContainer = element('messageList').children[0].children[1].children[0].children[0].children[0];
  assert.equal(latestContainer.children[0].children[0], oldLoader,
    'the downloaded image itself is displayed without another request');
  assert.equal(oldLoader.srcWrites, 1);
  assert.equal(latestContainer.children[2].textContent, '');

  const retryMessage = `[{ i: 19, t: 0, u: 'N0CALL', m: '![slow](attachment:${id})', p: 'green' }]`;
  run(`renderMessages(${retryMessage})`);
  const retryContainer = element('messageList').children[0].children[1].children[0].children[0].children[0];
  retryContainer.children[0].handlers.click();
  const retryLoader = loaders.at(-1);
  overrideFetch = async () => ({ status: 503, text: async () => 'SD storage busy' });
  await retryLoader.handlers.error();
  run(`renderMessages(${retryMessage})`);
  const updatedRetry = element('messageList').children[0].children[1].children[0].children[0].children[0];
  assert.equal(loaders.at(-1), retryLoader, 'refresh keeps the retry in progress');
  assert.equal(updatedRetry.children[1].textContent, 'Waiting to load image; retrying...');
  updatedRetry.children[0].handlers.click();
  timers.shift()();
  assert.equal(retryLoader.srcWrites, 1, 'cancelling after refresh stops the pending retry');
  assert.equal(updatedRetry.children[1].textContent, '');

  overrideFetch = null;

  let downloadAttempts = 0;
  overrideFetch = async () => ++downloadAttempts === 1
    ? { ok: false, status: 503, text: async () => 'SD storage busy' }
    : { ok: true, blob: async () => new Blob(['file']) };
  context.downloadLink = fileLink;
  context.downloadCancel = fileCancel;
  const downloading = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  await new Promise(setImmediate);
  assert.match(fileLink.textContent, /waiting to download/);
  run(`renderMessages([{ i: 18, t: 0, u: 'N0CALL',
    m: '[notes.pdf](attachment:${id})', p: 'green' }])`);
  const refreshedLink = element('messageList').children[0].children[1].children[0].children[0].children[0];
  const refreshedCancel = element('messageList').children[0].children[1].children[0].children[0].children[1];
  assert.match(refreshedLink.textContent, /waiting to download/);
  assert.equal(refreshedLink['aria-busy'], 'true');
  assert.equal(refreshedCancel.hidden, false);
  context.downloadLink = refreshedLink;
  context.downloadCancel = refreshedCancel;
  await run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  assert.equal(downloadAttempts, 1, 'rerendered link cannot start a second download');
  timers.shift()();
  await downloading;
  assert.equal(downloadAttempts, 2);
  assert.equal(refreshedLink['aria-busy'], undefined);
  assert.equal(refreshedCancel.hidden, true);
  assert.equal(refreshedLink.textContent, 'notes.pdf');
  assert.equal(body.children.at(-1).download, 'notes.pdf');
  assert.equal(body.children.at(-1).clicked, true);
  timers.shift()();
  assert.deepEqual(revokedUrls, ['blob:download']);
  overrideFetch = async () => ({ ok: false, status: 404 });
  await run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  assert.match(refreshedLink.textContent, /download failed: 404/);
  assert.equal(timers.length, 0, 'missing files do not retry indefinitely');

  const firstChunk = new Uint8Array(2500000).fill(17);
  const secondChunk = new Uint8Array(2500000).fill(42);
  let releaseChunk;
  const chunkReady = new Promise(resolve => { releaseChunk = resolve; });
  let reads = 0;
  overrideFetch = async () => ({
    ok: true, headers: new Headers({ 'Content-Length': '5000000', 'Content-Type': 'application/octet-stream' }),
    body: { getReader: () => ({ async read() {
      reads++;
      if (reads === 1) return { done: false, value: firstChunk };
      if (reads === 2) { await chunkReady; return { done: false, value: secondChunk }; }
      return { done: true };
    } }) }
  });
  const largeDownload = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  assert.match(refreshedLink.textContent, /starting download/);
  await new Promise(setImmediate);
  assert.match(refreshedLink.textContent, /50 %/);
  run(`renderMessages([{ i: 18, t: 0, u: 'N0CALL',
    m: '[notes.pdf](attachment:${id})', p: 'green' }])`);
  const progressLink = element('messageList').children[0].children[1].children[0].children[0].children[0];
  const progressCancel = element('messageList').children[0].children[1].children[0].children[0].children[1];
  assert.match(progressLink.textContent, /50 %/, 'progress survives a message refresh');
  context.downloadLink = progressLink;
  context.downloadCancel = progressCancel;
  await run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  assert.equal(reads, 2, 'a repeated click does not start another transfer');
  releaseChunk();
  await largeDownload;
  assert.equal(progressLink.textContent, 'notes.pdf');
  assert.equal(progressLink['aria-busy'], undefined);
  const largeBlob = downloadBlobs.at(-1);
  assert.equal(largeBlob.size, 5000000);
  assert.equal(largeBlob.type, 'application/octet-stream');
  assert.deepEqual(new Uint8Array(await largeBlob.arrayBuffer()),
    new Uint8Array(await new Blob([firstChunk, secondChunk]).arrayBuffer()));
  timers.shift()();

  let releaseUnknown;
  const unknownReady = new Promise(resolve => { releaseUnknown = resolve; });
  let unknownReads = 0;
  overrideFetch = async () => ({
    ok: true, headers: new Headers(),
    body: { getReader: () => ({ async read() {
      if (++unknownReads === 1) return { done: false, value: new Uint8Array([1, 2, 3]) };
      await unknownReady;
      return { done: true };
    } }) }
  });
  const unknownDownload = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  await new Promise(setImmediate);
  assert.match(progressLink.textContent, /3 B downloaded/);
  releaseUnknown();
  await unknownDownload;
  assert.equal(downloadBlobs.at(-1).size, 3);
  assert.equal(progressLink.textContent, 'notes.pdf');
  timers.shift()();

  let retryReads = 0;
  let streamAttempts = 0;
  overrideFetch = async () => {
    streamAttempts++;
    return {
      ok: true, headers: new Headers(),
      body: { getReader: () => ({ async read() {
        if (streamAttempts === 1) {
          if (++retryReads === 1) return { done: false, value: new Uint8Array([99]) };
          throw new Error('transfer interrupted');
        }
        return ++retryReads === 3
          ? { done: false, value: new Uint8Array([1, 2]) } : { done: true };
      } }) }
    };
  };
  const interruptedDownload = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  await new Promise(setImmediate);
  assert.match(progressLink.textContent, /waiting to download/);
  timers.shift()();
  await interruptedDownload;
  assert.equal(streamAttempts, 2);
  assert.deepEqual([...new Uint8Array(await downloadBlobs.at(-1).arrayBuffer())], [1, 2],
    'a retry discards the interrupted transfer instead of saving partial bytes');
  assert.equal(progressLink.textContent, 'notes.pdf');
  timers.shift()();

  const blobsBeforeCancel = downloadBlobs.length;
  let cancelledSignal;
  overrideFetch = async (url, options) => {
    cancelledSignal = options.signal;
    let read = 0;
    return {
      ok: true, headers: new Headers({ 'Content-Length': '100' }),
      body: { getReader: () => ({ read() {
        if (++read === 1) return Promise.resolve({ done: false, value: new Uint8Array(10) });
        return new Promise((resolve, reject) => {
          options.signal.addEventListener('abort', () => reject(new Error('aborted')), { once: true });
        });
      } }) }
    };
  };
  const cancelledDownload = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  await new Promise(setImmediate);
  assert.match(progressLink.textContent, /10 %/);
  assert.equal(progressCancel.hidden, false);
  run(`renderMessages([{ i: 18, t: 0, u: 'N0CALL',
    m: '[notes.pdf](attachment:${id})', p: 'green' }])`);
  const cancelLink = element('messageList').children[0].children[1].children[0].children[0].children[0];
  const cancelButton = element('messageList').children[0].children[1].children[0].children[0].children[1];
  assert.equal(cancelButton.hidden, false, 'cancel remains available after refresh');
  cancelButton.handlers.click();
  await cancelledDownload;
  assert.equal(cancelledSignal.aborted, true);
  assert.equal(cancelButton.hidden, true);
  assert.equal(cancelLink.textContent, 'notes.pdf');
  assert.equal(cancelLink['aria-busy'], undefined);
  assert.equal(downloadBlobs.length, blobsBeforeCancel, 'cancel does not save partial data');
  assert.equal(timers.length, 0, 'cancel does not schedule a retry');

  context.downloadLink = cancelLink;
  context.downloadCancel = cancelButton;
  overrideFetch = (url, options) => new Promise((resolve, reject) => {
    options.signal.addEventListener('abort', () => reject(new Error('aborted')), { once: true });
  });
  const cancelledStart = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  assert.match(cancelLink.textContent, /starting download/);
  cancelButton.handlers.click();
  await cancelledStart;
  assert.equal(cancelButton.hidden, true);
  assert.equal(cancelLink.textContent, 'notes.pdf');
  assert.equal(timers.length, 0, 'cancelling before headers does not schedule a retry');

  let downloadBusyAttempts = 0;
  overrideFetch = async () => {
    downloadBusyAttempts++;
    return { ok: false, status: 503, text: async () => 'SD storage busy' };
  };
  const cancelledRetry = run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  await new Promise(setImmediate);
  assert.match(cancelLink.textContent, /waiting to download/);
  assert.equal(timers.length, 1);
  cancelButton.handlers.click();
  await cancelledRetry;
  assert.equal(timers.length, 0, 'cancel clears the pending retry timer');
  assert.equal(downloadBusyAttempts, 1);
  assert.equal(cancelButton.hidden, true);
  assert.equal(cancelLink.textContent, 'notes.pdf');

  overrideFetch = async () => ({ ok: true, blob: async () => new Blob(['fresh']) });
  await run(`downloadAttachment(downloadLink, 'notes.pdf', downloadCancel)`);
  assert.equal(await downloadBlobs.at(-1).text(), 'fresh', 'a download can be restarted after cancellation');
  timers.shift()();
  overrideFetch = null;

  await row.children[2].handlers.click();
  assert.equal(run('selectedAttachments.length'), 0);
  assert.equal(element('messageText').value, '');
  assert.ok(requests.some(request => request.options?.method === 'DELETE'));

  confirmResize = false;
  const maxFileSize = 6000000;
  input.files = [{ name: 'too-big.jpg', type: 'image/jpeg', size: maxFileSize + 1 }];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 0);
  assert.match(element('formStatus').textContent, /6 MB/);

  input.files = [{ name: 'max.pdf', type: 'application/pdf', size: maxFileSize }];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 1);
  assert.equal(run('selectedAttachments[0].file.size'), maxFileSize);
  assert.equal(element('attachmentList').children[0].children[0].textContent, 'max.pdf (6.0 MB)');
  await element('attachmentList').children[0].children[1].handlers.click();
  assert.equal(run('selectedAttachments.length'), 0);

  const original = { name: 'original.png', type: 'image/png', size: 1000 };
  input.files = [original, { name: 'notes.pdf', type: 'application/pdf', size: 100 }];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 2);
  assert.strictEqual(run('selectedAttachments[0].file'), original, 'original choice preserves the file');
  assert.equal(run('selectedAttachments[1].image'), false);
  assert.match(run('textWithAttachments()'), /\[notes.pdf\]\(attachment:/);
  input.files = [
    { name: 'one.txt', type: 'text/plain', size: 2 },
    { name: 'two.txt', type: 'text/plain', size: 2 },
    { name: 'three.txt', type: 'text/plain', size: 2 }
  ];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 2);
  assert.match(element('formStatus').textContent, /at most 4/);

  const editPromise = run(`openEditDialog({
    u: 'N0CALL', m: '![photo](attachment:${id})', p: 'green'
  })`);
  assert.equal(run('editAttachments.length'), 1);
  element('editAttachmentFiles').files = [{ name: 'new.txt', type: 'text/plain', size: 12 }];
  await element('editAttachmentFiles').handlers.change();
  assert.equal(run('editAttachments.length'), 2);
  await element('editForm').handlers.submit({ preventDefault() {} });
  const edited = await editPromise;
  assert.match(edited.text, /!\[photo\]\(attachment:/);
  assert.match(edited.text, /\[new.txt\]\(attachment:/);

  const failedEditRequestStart = requests.length;
  overrideFetch = async (url, options) => {
    if (url.includes('/attachments/upload?'))
      return { ok: true, status: 201, json: async () => ({ uploaded: true }) };
    if (url.includes('/admin/message?id=9'))
      return { ok: false, status: 400, json: async () => ({}) };
    if (options?.method === 'DELETE')
      return { ok: true, status: 200, json: async () => ({ discarded: true }) };
    throw new Error(`unexpected request: ${url}`);
  };
  const failedEdit = run(`editMessage({ i: 9, u: 'N0CALL', m: 'old message', p: 'green' })`);
  await Promise.resolve();
  element('editAttachmentFiles').files = [{ name: 'failed.txt', type: 'text/plain', size: 12 }];
  await element('editAttachmentFiles').handlers.change();
  await element('editForm').handlers.submit({ preventDefault() {} });
  await failedEdit;
  assert.ok(requests.slice(failedEditRequestStart)
    .some(request => request.options?.method === 'DELETE'),
  'staged attachments are discarded when an edit is rejected');
  overrideFetch = null;

  run(`selectedAttachments = [{
    id: 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa', name: 'retry.txt',
    file: new Blob(['abc']), preview: null, image: false
  }]`);
  let attempts = 0;
  overrideFetch = async url => {
    if (url.includes('/upload?')) {
      if (attempts++ === 0) throw new Error('connection lost');
      return { ok: false, status: 409 };
    }
    if (url.includes('/staged?'))
      return { ok: true, json: async () => ({ size: 3 }) };
    throw new Error('unexpected request');
  };
  await assert.rejects(run('uploadAttachments()'), /Upload status unknown/);
  await run('uploadAttachments()');
  assert.equal(run('selectedAttachments[0].dataUploaded'), true);

  run(`selectedAttachments = [{
    id: 'cccccccccccccccccccccccccccccccc', name: 'busy-status.txt',
    file: new Blob(['abc']), preview: null, image: false,
    dataUploaded: false, dataUploadedUncertain: true
  }]`);
  let busyStatusAttempts = 0;
  overrideFetch = async url => {
    if (url.includes('/upload?')) return { ok: false, status: 409 };
    if (url.includes('/staged?')) {
      if (++busyStatusAttempts === 1)
        return { ok: false, status: 503, json: async () => ({ error: 'board_busy' }) };
      return { ok: true, status: 200, json: async () => ({ size: 3 }) };
    }
    throw new Error(`unexpected request: ${url}`);
  };
  const pendingBusyStatusCheck = run('uploadAttachments()');
  await new Promise(setImmediate);
  assert.equal(busyStatusAttempts, 1);
  assert.equal(timers.length, 1, 'a busy staged-status response schedules a retry');
  timers.pop()();
  await pendingBusyStatusCheck;
  assert.equal(busyStatusAttempts, 2, 'the staged-status request retries after contention');
  assert.equal(run('selectedAttachments[0].dataUploaded'), true);
  assert.equal(run('selectedAttachments[0].dataUploadedUncertain'), false);

  run('selectedAttachments[0].dataUploaded = false; ' +
      'selectedAttachments[0].dataUploadedUncertain = true');
  let exhaustedStatusAttempts = 0;
  overrideFetch = async url => {
    if (url.includes('/upload?')) return { ok: false, status: 409 };
    if (url.includes('/staged?')) {
      exhaustedStatusAttempts++;
      return { ok: false, status: 503, json: async () => ({ error: 'board_busy' }) };
    }
    throw new Error(`unexpected request: ${url}`);
  };
  const pendingExhaustedStatusCheck = run('uploadAttachments()');
  for (let retry = 0; retry < 8; retry++) {
    await new Promise(setImmediate);
    assert.equal(timers.length, 1, 'staged status continues waiting while the card is busy');
    timers.pop()();
  }
  await assert.rejects(pendingExhaustedStatusCheck, /SD storage is still busy/,
    'a busy status probe reports contention only after its retries');
  assert.equal(exhaustedStatusAttempts, 9);

  run(`selectedAttachments = [{
    id: 'dddddddddddddddddddddddddddddddd', name: 'remove.txt',
    file: new Blob(['abc']), preview: null, image: false, dataUploaded: true
  }]`);
  run('renderAttachmentSelection()');
  let busyDeleteAttempts = 0;
  overrideFetch = async () => {
    if (++busyDeleteAttempts === 1)
      return { ok: false, status: 503, json: async () => ({ error: 'board_busy' }) };
    return { ok: true, status: 200 };
  };
  const pendingBusyDelete = element('attachmentList').children[0].children[1].handlers.click();
  await new Promise(setImmediate);
  assert.equal(busyDeleteAttempts, 1);
  assert.equal(timers.length, 1, 'a busy staged-delete response schedules a retry');
  timers.pop()();
  await pendingBusyDelete;
  assert.equal(busyDeleteAttempts, 2, 'the staged delete retries after contention');

  let exhaustedDeleteAttempts = 0;
  overrideFetch = async () => {
    exhaustedDeleteAttempts++;
    return { ok: false, status: 503, json: async () => ({ error: 'board_busy' }) };
  };
  const pendingExhaustedDelete = run(`discardStagedAttachments([{
    id: 'eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee', dataUploaded: true
  }])`);
  for (let retry = 0; retry < 8; retry++) {
    await new Promise(setImmediate);
    assert.equal(timers.length, 1, 'staged cleanup keeps waiting while the card is busy');
    timers.pop()();
  }
  await pendingExhaustedDelete;
  assert.equal(exhaustedDeleteAttempts, 9);
  assert.match(element('adminStatus').textContent, /cleaned up on restart/,
    'cleanup reports failure only after busy retries are exhausted');

  overrideFetch = null;

  run(`selectedAttachments = [{
    id: 'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb', name: 'busy.txt',
    file: new Blob(['abc']), preview: null, image: false
  }]`);
  let busyAttempts = 0;
  overrideFetch = async () => ++busyAttempts === 1
    ? { ok: false, status: 503, json: async () => ({ error: 'upload_busy' }) }
    : { ok: true, status: 201, json: async () => ({ uploaded: true }) };
  const busyUpload = run('uploadAttachments()');
  await new Promise(setImmediate);
  assert.equal(busyAttempts, 1);
  assert.equal(timers.length, 1, 'a busy response schedules a retry');
  timers.shift()();
  await busyUpload;
  assert.equal(busyAttempts, 2, 'the upload retries after transient SD contention');
  assert.equal(run('selectedAttachments[0].dataUploaded'), true);
  run('selectedAttachments[0].dataUploaded = false');
  overrideFetch = async () => ({
    ok: false, status: 503, json: async () => ({ error: 'upload_busy' })
  });
  const exhaustedBusyUpload = run('uploadAttachments()');
  for (let retry = 0; retry < 8; retry++) {
    await new Promise(setImmediate);
    assert.equal(timers.length, 1);
    timers.shift()();
  }
  await assert.rejects(exhaustedBusyUpload, /Upload failed: upload_busy/,
    'busy retries stop after a bounded wait');
  overrideFetch = null;

  run('selectedAttachments = []');
  decodeFailure = true;
  confirmResize = true;
  input.files = [{ name: 'broken.png', type: 'image/png', size: 12 }];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 1);
  assert.equal(run('selectedAttachments[0].image'), false, 'unrenderable images can be attached as files');
  decodeFailure = false;
  run('selectedAttachments = []');
  input.files = [{ name: 'empty.txt', type: 'text/plain', size: 0 }];
  await input.handlers.change();
  assert.equal(run('selectedAttachments.length'), 1, 'empty files are supported');

  mounted = false;
  await run('refreshAttachmentAvailability()');
  assert.equal(element('editAttachmentControls').hidden, true);
  const unavailable = run(`renderMarkdown("[file](attachment:${id})")`);
  assert.equal(unavailable.children[0].children[0].textContent, '📎 file (unavailable)');
  run('attachmentStorageAvailable = null');
  overrideFetch = async () => { throw new Error('offline'); };
  await run('refreshAttachmentAvailability()');
  const checking = run(`renderMarkdown("[file](attachment:${id})")`);
  assert.match(checking.children[0].children[0].textContent, /checking storage/);
  mounted = true;
  overrideFetch = null;
  timers.shift()();
  await new Promise(setImmediate);
  assert.equal(run('attachmentStorageAvailable'), true, 'status check recovers automatically');
  console.log('Board attachment UI tests passed.');
}

main().catch(error => { console.error(error); process.exitCode = 1; });
