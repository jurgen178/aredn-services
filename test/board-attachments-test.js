const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const source = fs.readFileSync(path.join(__dirname, '..', 'BoardPage.h'), 'utf8');
const fullScript = source.match(/<script>([\s\S]*?)<\/script>/)[1];
const startup = fullScript.lastIndexOf('    refreshAdminState();');
assert.ok(startup > 0, 'board startup exists');
const script = fullScript.slice(0, startup);

function makeElement(tag) {
  return {
    tag, children: [], handlers: {}, value: '', hidden: false, disabled: false,
    textContent: '', files: [], selectionStart: 0, selectionEnd: 0,
    classList: { toggle() {}, add() {}, remove() {} },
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
    setRangeText(text, start, end) {
      this.value = this.value.slice(0, start) + text + this.value.slice(end);
      this.selectionStart = this.selectionEnd = start + text.length;
    },
    setAttribute(name, value) { this[name] = value; }, removeAttribute(name) { delete this[name]; }, focus() {},
    showModal() { this.open = true; }, close() { this.open = false; },
    getContext() { return { fillRect() {}, drawImage() {} }; },
    toBlob(callback) { callback(new Blob(['jpeg'], { type: 'image/jpeg' })); }
  };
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
  const context = vm.createContext({
    document: {
      getElementById: element,
      createElement: makeElement,
      createTextNode: text => ({ tag: '#text', textContent: text }),
      createDocumentFragment: () => makeElement('#fragment'),
      addEventListener() {}
    },
    window: { confirm: () => confirmResize, setTimeout() {} },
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
    Event: class { constructor(type) { this.type = type; } },
    performance: { now: () => 0 }
  });
  vm.runInContext(script, context);
  const run = text => vm.runInContext(text, context);
  await run('refreshAttachmentAvailability()');
  assert.equal(element('attachmentControls').hidden, true, 'no card hides attachment controls');
  mounted = true;
  await run('refreshAttachmentAvailability()');
  assert.equal(element('attachmentControls').hidden, false);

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
  assert.match(button.children[0].src, /preview=1/);
  assert.equal(new URL(button.children[0].src, 'http://localhost').searchParams.get('name'),
    'photo-preview.jpg');
  assert.equal(fragment.children[0].children.length, 1, 'images do not have a separate download link');
  assert.equal(button['aria-expanded'], 'false');
  button.handlers.click();
  assert.match(button.children[0].src, /preview=1/, 'preview stays until the original is loaded');
  assert.equal(button['aria-busy'], 'true');
  assert.match(loaders[0].src, /image=1/);
  assert.equal(new URL(loaders[0].src, 'http://localhost').searchParams.get('name'), 'photo');
  loaders[0].handlers.load();
  assert.match(button.children[0].src, /image=1/);
  assert.equal(new URL(button.children[0].src, 'http://localhost').searchParams.get('name'), 'photo');
  assert.equal(button['aria-expanded'], 'true');
  assert.match(button.className, /expanded/);
  const refreshed = run(`renderMarkdown("![photo](attachment:${id})", 1)`).children[0].children[0].children[0];
  assert.match(refreshed.children[0].src, /image=1/, 'expanded image stays open on refresh');
  const otherMessage = run(`renderMarkdown("![photo](attachment:${id})", 2)`).children[0].children[0].children[0];
  assert.match(otherMessage.children[0].src, /preview=1/, 'other messages remain collapsed');
  refreshed.handlers.click();
  assert.match(refreshed.children[0].src, /preview=1/);
  assert.equal(refreshed['aria-expanded'], 'false');
  assert.equal(refreshed.children[0].alt, 'photo');
  const broken = run(`renderMarkdown("![gone](attachment:${id})", 3)`).children[0].children[0];
  broken.children[0].children[0].handlers.error();
  assert.equal(broken.replacement.className, 'attachment-unavailable');
  assert.equal(broken.replacement.textContent, '📎 gone (unavailable)');
  const collapsed = run(`renderMarkdown("![photo](attachment:${id})", 1)`).children[0].children[0].children[0];
  assert.match(collapsed.children[0].src, /preview=1/, 'collapsed state survives refresh');
  const fileFragment = run(`renderMarkdown("[notes.pdf](attachment:${id})")`);
  const fileLink = fileFragment.children[0].children[0];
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
  console.log('Board attachment UI tests passed.');
}

main().catch(error => { console.error(error); process.exitCode = 1; });
