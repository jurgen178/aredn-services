#pragma once

#include <Arduino.h>

// Store the complete UI in flash; the firmware can serve it without a filesystem asset.
static const char BOARD_PAGE[] PROGMEM = R"AREDNHTML(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#173b33">
  <title>AREDN Message Board</title>
  <style>
    :root {
      color-scheme: light;
      --ink: #172722;
      --muted: #5c6e66;
      --paper: #f3f5ef;
      --surface: #ffffff;
      --line: #d7ded7;
      --green: #173b33;
      --green-light: #e4eee8;
      --orange: #c55b36;
      --danger: #a2382d;
      font-family: "Trebuchet MS", "Segoe UI", sans-serif;
      font-synthesis: none;
      text-rendering: optimizeLegibility;
    }

    * { box-sizing: border-box; }
    [hidden] { display: none !important; }

    body {
      margin: 0;
      color: var(--ink);
      background-color: var(--paper);
      background-image: radial-gradient(#cbd5cc 0.65px, transparent 0.65px);
      background-size: 16px 16px;
      min-width: 320px;
    }

    .topbar {
      color: #f6f7f2;
      background: var(--green);
      border-bottom: 5px solid var(--orange);
    }

    .topbar-inner {
      width: min(1120px, 100%);
      min-height: 176px;
      margin: 0 auto;
      padding: 28px 28px 26px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 24px;
    }

    .header-label {
      margin: 0 0 8px;
      color: #c8d9ce;
      font-size: 0.76rem;
      font-weight: 700;
      text-transform: uppercase;
    }

    .header-label-link {
      color: inherit;
      text-decoration: none;
    }

    .header-label-link:hover,
    .header-label-link:focus-visible {
      text-decoration: underline;
      text-underline-offset: 3px;
    }

    .header-label-link:focus-visible {
      outline: 2px solid #e2a34c;
      outline-offset: 3px;
    }

    h1 {
      margin: 0;
      font-size: 2.4rem;
      line-height: 1.1;
      font-weight: 700;
    }

    .intro {
      margin: 9px 0 0;
      color: #d8e3dc;
      max-width: 48ch;
      line-height: 1.45;
    }

    .experimental-note {
      margin: 8px 0 0;
      color: #e2a34c;
      font-size: 0.72rem;
      line-height: 1.35;
    }

    .experimental-note a {
      color: inherit;
    }

    .network-state {
      display: flex;
      align-items: center;
      gap: 10px;
      flex: 0 0 auto;
      color: #e4eee8;
      font-size: 0.9rem;
    }

    .header-indicators { display: grid; justify-items: end; gap: 12px; }
    .device-clock { display: grid; justify-items: end; gap: 4px; text-align: right; }
    .device-clock time {
      min-width: 9ch;
      color: #fff;
      font-size: 2.25rem;
      font-variant-numeric: tabular-nums;
      font-weight: 700;
      line-height: 1;
    }
    .device-clock-date { color: #d8e3dc; font-size: 0.86rem; }
    .device-clock-source { color: #c8d9ce; font-size: 0.68rem; font-weight: 700; }

    .state-dot {
      width: 10px;
      height: 10px;
      border-radius: 50%;
      background: #e2a34c;
      box-shadow: 0 0 0 4px rgb(255 255 255 / 12%);
    }

    .state-dot.online { background: #8ed1a2; }
    .state-dot.offline { background: #e78372; }

    main {
      width: min(1120px, 100%);
      margin: 0 auto;
      padding: 32px 28px 24px;
      display: grid;
      grid-template-columns: minmax(280px, 0.82fr) minmax(0, 1.18fr);
      align-items: start;
      gap: 44px;
    }

    section { min-width: 0; }

    .section-head {
      min-height: 48px;
      margin-bottom: 20px;
      display: flex;
      align-items: center;
      gap: 12px;
      border-bottom: 1px solid var(--line);
    }

    .section-mark {
      color: var(--orange);
      font-size: 0.75rem;
      font-weight: 800;
    }

    h2 {
      margin: 0;
      font-size: 1.22rem;
      line-height: 1.25;
    }

    label {
      display: block;
      margin: 16px 0 7px;
      font-size: 0.9rem;
      font-weight: 700;
    }

    input, textarea, select {
      display: block;
      width: 100%;
      border: 1px solid #aebdb3;
      border-radius: 5px;
      padding: 12px 13px;
      color: var(--ink);
      background: var(--surface);
      font: inherit;
      font-size: 1rem;
    }

    input { min-height: 48px; }

    textarea {
      min-height: 138px;
      resize: vertical;
      line-height: 1.5;
    }

    input:focus, textarea:focus, select:focus, button:focus-visible {
      outline: 3px solid #d9945e;
      outline-offset: 2px;
      border-color: var(--orange);
    }

    .field-note {
      display: flex;
      justify-content: space-between;
      gap: 12px;
      margin-top: 6px;
      color: var(--muted);
      font-size: 0.78rem;
    }

    button {
      min-height: 46px;
      border: 0;
      border-radius: 5px;
      padding: 0 18px;
      color: #fff;
      background: var(--green);
      font: inherit;
      font-weight: 700;
      cursor: pointer;
    }

    button:hover:not(:disabled) { background: #24564a; }
    button:disabled { cursor: wait; opacity: 0.78; }

    .send-button {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 10px;
      margin-top: 18px;
    }

    .spinner {
      width: 16px;
      height: 16px;
      border: 2px solid rgb(255 255 255 / 38%);
      border-top-color: #fff;
      border-radius: 50%;
      animation: spin 0.8s linear infinite;
    }

    .spinner[hidden] { display: none; }

    @keyframes spin { to { transform: rotate(360deg); } }

    .form-status {
      min-height: 44px;
      margin: 12px 0 0;
      color: var(--muted);
      font-size: 0.9rem;
      line-height: 1.45;
    }

    .form-status.error { color: var(--danger); }

    .clock-setup {
      margin: 0 0 20px;
      padding: 0 0 18px;
      border-bottom: 1px solid var(--line);
    }

    .clock-setup[hidden] { display: none; }
    .clock-status { margin: 0 0 10px; color: var(--muted); font-size: 0.88rem; line-height: 1.45; }
    .clock-controls { display: grid; grid-template-columns: minmax(0, 1fr) auto; gap: 8px; align-items: end; }
    .clock-controls label { grid-column: 1 / -1; margin: 0; }
    .clock-controls input { min-width: 0; }
    .clock-controls button { min-height: 48px; }

    .feed-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 16px;
    }

    .section-head.feed-head { flex-wrap: wrap; }
    .feed-title { display: flex; align-items: center; gap: 12px; }
    .board-actions { display: flex; gap: 8px; margin-left: auto; }

    .board-action-button {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      min-height: 38px;
      padding: 0 12px;
      color: var(--green);
      background: var(--green-light);
      font-size: 0.86rem;
      text-decoration: none;
    }

    .board-action-button[hidden] { display: none; }

    .board-action-button:hover:not(:disabled) { background: #d3e3d8; }

    .feed-info {
      min-height: 24px;
      margin: -7px 0 12px;
      color: var(--muted);
      font-size: 0.82rem;
    }

    .message-search {
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto auto auto;
      gap: 8px;
      margin: 0 0 14px;
    }

    .message-search input { min-width: 0; }
    .message-search select { min-width: 130px; }
    .message-search button { min-height: 42px; padding: 0 13px; font-size: 0.86rem; }

    .message-list {
      display: grid;
      gap: 10px;
    }

    .message {
      padding: 15px 16px 16px;
      border: 1px solid var(--line);
      border-left: 4px solid #759985;
      border-radius: 5px;
      background: var(--surface);
      overflow-wrap: anywhere;
    }

    .message.priority-green { border-left-color: #759985; }
    .message.priority-orange { border-left-color: #e68a00; }
    .message.priority-red { border-left-color: #c62828; }

    .message-meta {
      padding: 6px 8px;
      border-radius: 4px;
      background: var(--green-light);
      display: flex;
      justify-content: space-between;
      align-items: baseline;
      gap: 12px;
      margin-bottom: 8px;
    }

    .message.priority-orange .message-meta { background: #fff0cf; }
    .message.priority-red .message-meta { background: #ffe5e5; }

    .message-name { font-weight: 700; }
    .message-priority {
      display: inline-block;
      padding: 2px 6px;
      border-radius: 3px;
      font-size: 0.7rem;
      font-weight: 700;
      text-transform: uppercase;
    }
    .message-priority-green { color: #216e39; background: #dff3e4; }
    .message-priority-orange { color: #8a4b00; background: #ffe7b3; }
    .message-priority-red { color: #a61b1b; background: #ffd6d6; }
    .message-age { color: var(--muted); font-size: 0.78rem; white-space: nowrap; }
    .message-text { margin: 0; line-height: 1.5; overflow-wrap: anywhere; }
    .message-text p { margin: 0 0 10px; }
    .message-text p:last-child { margin-bottom: 0; }
    .message-text h1,
    .message-text h2,
    .message-text h3 { margin: 0 0 8px; line-height: 1.25; }
    .message-text h1 { font-size: 1.35rem; }
    .message-text h2 { font-size: 1.2rem; }
    .message-text h3 { font-size: 1.08rem; }
    .message-text ul { margin: 0 0 10px; padding-left: 24px; }
    .message-text li { padding-left: 3px; }
    .message-text code { padding: 1px 4px; border-radius: 3px; color: var(--green); background: var(--green-light); font: 0.9em ui-monospace, SFMono-Regular, Consolas, monospace; }
    .message-text a { color: var(--green); }
    .attachment-list { display: grid; gap: 8px; margin: 10px 0; }
    .attachment-item { display: flex; flex-wrap: wrap; align-items: center; gap: 8px; }
    .attachment-item span { flex: 1 1 130px; overflow-wrap: anywhere; }
    .attachment-item button { min-height: 34px; padding: 0 10px; }
    .attachment-image { display: inline-flex; flex-direction: column; align-items: flex-start; max-width: 100%; vertical-align: middle; }
    .attachment-preview { position: relative; display: inline-block; max-width: 180px; padding: 0; background: transparent; }
    .attachment-preview:hover:not(:disabled) { background: transparent; }
    .attachment-preview img { display: block; max-width: 100%; max-height: 150px; }
    .attachment-preview.expanded { max-width: 100%; }
    .attachment-preview.expanded img { max-height: none; }
    .attachment-preview.loading { cursor: progress; }
    .attachment-loading-status { color: var(--muted); font-size: 0.85em; }
    .attachment-loading-status:not(:empty) { margin-top: 3px; }
    .attachment-caption { margin-top: 3px; color: var(--muted); font-size: 0.85em; }
    .attachment-unavailable { color: #8a8f98; font-style: italic; }
    .attachment-download-cancel { margin-left: 8px; padding: 3px 8px; font-size: 0.8em; }

    .message-admin-actions {
      display: flex;
      gap: 8px;
      margin-top: 12px;
    }

    .message-admin-actions button,
    .admin-secondary {
      min-height: 34px;
      padding: 0 11px;
      color: var(--green);
      background: var(--green-light);
      font-size: 0.82rem;
    }

    .message-admin-actions button:hover:not(:disabled),
    .admin-secondary:hover:not(:disabled) { background: #d3e3d8; }

    .admin-panel {
      grid-column: 1 / -1;
      padding-top: 4px;
      border-top: 1px solid var(--line);
    }

    .admin-login,
    .admin-controls {
      display: flex;
      align-items: end;
      flex-wrap: wrap;
      gap: 10px;
    }

    .admin-login label { margin: 0; }
    .admin-login input { width: min(280px, 100%); }
    .admin-note { margin: 8px 0 0; color: var(--muted); font-size: 0.74rem; }
    .admin-controls[hidden], .admin-login[hidden] { display: none; }
    .admin-status { min-height: 24px; margin: 10px 0 0; color: var(--muted); font-size: 0.84rem; }
    .admin-status.error { color: var(--danger); }

    .operation-dialog {
      position: fixed;
      inset: 0;
      z-index: 10;
      display: grid;
      place-items: center;
      padding: 24px;
      background: rgb(23 39 34 / 28%);
    }

    .operation-dialog[hidden] { display: none; }

    .operation-dialog-panel {
      width: min(360px, 100%);
      padding: 24px;
      border: 1px solid var(--line);
      border-radius: 5px;
      color: var(--ink);
      background: var(--surface);
      box-shadow: 0 14px 40px rgb(23 39 34 / 20%);
      text-align: center;
    }

    .operation-dialog-spinner {
      width: 28px;
      height: 28px;
      margin: 0 auto 14px;
      border: 3px solid #c9d7cd;
      border-top-color: var(--orange);
      border-radius: 50%;
      animation: spin 0.8s linear infinite;
    }

    .operation-dialog-title {
      margin: 0;
      font-size: 1.1rem;
    }

    .operation-dialog-message {
      margin: 8px 0 0;
      color: var(--muted);
      font-size: 0.9rem;
      line-height: 1.45;
    }

    .edit-dialog {
      position: fixed;
      inset: 0;
      z-index: 9;
      display: grid;
      place-items: center;
      padding: 24px;
      background: rgb(23 39 34 / 28%);
    }

    .edit-dialog[hidden] { display: none; }

    .edit-dialog-panel {
      width: min(520px, 100%);
      padding: 24px;
      border: 1px solid var(--line);
      border-radius: 5px;
      color: var(--ink);
      background: var(--surface);
      box-shadow: 0 14px 40px rgb(23 39 34 / 20%);
    }

    .edit-dialog-title { margin: 0 0 18px; font-size: 1.1rem; }
    .edit-dialog-actions {
      display: flex;
      justify-content: flex-end;
      gap: 8px;
      margin-top: 18px;
    }
    .edit-dialog-actions .admin-secondary { min-height: 46px; }

    .empty-state {
      padding: 24px 0;
      color: var(--muted);
      line-height: 1.5;
    }

    footer {
      width: min(1120px, 100%);
      margin: 0 auto;
      padding: 17px 28px 26px;
      border-top: 1px solid var(--line);
      color: var(--muted);
      font-size: 0.8rem;
      line-height: 1.5;
    }

    @media (max-width: 780px) {
      h1 { font-size: 1.9rem; }

      .topbar-inner {
        min-height: 0;
        padding: 24px 20px 22px;
        align-items: flex-start;
        flex-direction: column;
        gap: 15px;
      }

      .header-indicators {
        width: 100%;
        display: flex;
        align-items: center;
        justify-content: space-between;
      }

      .device-clock { justify-items: start; text-align: left; }
      .device-clock time { font-size: 1.85rem; }

      main {
        padding: 24px 20px 20px;
        grid-template-columns: minmax(0, 1fr);
        gap: 34px;
      }

      footer { padding: 16px 20px 24px; }
      .send-button { width: 100%; }
      .clock-controls { grid-template-columns: minmax(0, 1fr); }
      .message-search { grid-template-columns: minmax(0, 1fr) auto auto; }
      .message-search input { grid-column: 1 / -1; }
    }

    @media (prefers-reduced-motion: reduce) {
      *, *::before, *::after {
        scroll-behavior: auto !important;
        animation-duration: 0.01ms !important;
        animation-iteration-count: 1 !important;
      }
    }
  </style>
</head>
<body>
  <div id="operationDialog" class="operation-dialog" role="dialog" aria-modal="true" aria-labelledby="operationDialogTitle" hidden>
    <div class="operation-dialog-panel">
      <div class="operation-dialog-spinner" aria-hidden="true"></div>
      <h2 id="operationDialogTitle" class="operation-dialog-title">Working</h2>
      <p id="operationDialogMessage" class="operation-dialog-message">The board is saving your change.</p>
    </div>
  </div>
  <div id="editDialog" class="edit-dialog" role="dialog" aria-modal="true" aria-labelledby="editDialogTitle" hidden>
    <form id="editForm" class="edit-dialog-panel">
      <h2 id="editDialogTitle" class="edit-dialog-title">Edit message</h2>
      <label for="editName">Name or callsign</label>
      <input id="editName" maxlength="32" required>
      <label for="editText">Message</label>
      <textarea id="editText" maxlength="1024" rows="5" required></textarea>
      <label for="editPriority">Priority</label>
      <select id="editPriority">
        <option value="green">Green · normal</option>
        <option value="orange">Orange · important</option>
        <option value="red">Red · urgent</option>
      </select>
      <div id="editAttachmentControls" hidden>
        <label for="editAttachmentFiles">Attachments (up to 4 files, max 6 MB per file)</label>
        <input id="editAttachmentFiles" type="file" multiple>
        <div id="editAttachmentList" class="attachment-list"></div>
      </div>
      <p id="editAttachmentStatus" class="form-status" role="status"></p>
      <div class="edit-dialog-actions">
        <button id="editCancelButton" class="admin-secondary" type="button">Cancel</button>
        <button id="editSaveButton" type="submit">Save</button>
      </div>
    </form>
  </div>
  <header class="topbar">
    <div class="topbar-inner">
      <div>
        <p class="header-label"><a class="header-label-link" href="/" title="Open the AREDN services portal">AREDN · Local message service</a></p>
        <h1>Message Board</h1>
        <p class="intro">Short updates for everyone on the network.</p>
        <p class="experimental-note">EXPERIMENTAL ESP32 WEB SERVICE · <a href="https://github.com/jurgen178/aredn-services" target="_blank" rel="noopener noreferrer">Project on GitHub</a></p>
      </div>
      <div class="header-indicators">
        <div class="device-clock" aria-label="Device clock">
          <time id="deviceClock">TIME NOT SET</time>
          <span id="deviceClockDate" class="device-clock-date">Awaiting client time</span>
          <span id="deviceClockSource" class="device-clock-source">CLOCK STATUS UNKNOWN</span>
        </div>
        <div class="network-state" aria-live="polite">
          <span id="networkDot" class="state-dot" aria-hidden="true"></span>
          <span id="networkText">Checking service</span>
        </div>
      </div>
    </div>
  </header>

  <main>
    <section aria-labelledby="composeTitle">
      <div class="section-head">
        <span class="section-mark">01</span>
        <h2 id="composeTitle">Write a message</h2>
      </div>
      <div id="clockSetup" class="clock-setup" hidden>
        <p id="clockStatus" class="clock-status" role="status" aria-live="polite">Checking device time.</p>
        <form id="clockForm">
          <div class="clock-controls">
            <label for="deviceDateTime">Set device date and time</label>
            <input id="deviceDateTime" type="datetime-local" required>
            <button type="submit">Set device time</button>
          </div>
        </form>
      </div>
      <form id="messageForm">
        <label for="author">Name or callsign</label>
        <input id="author" name="name" maxlength="32" autocomplete="nickname" required>

        <label for="messageText">Message</label>
        <textarea id="messageText" name="text" maxlength="1024" rows="5" required></textarea>
        <div class="field-note">
          <span>Up to 1024 characters</span>
          <span id="characterCount">0 / 1024</span>
        </div>
        <label for="messagePriority">Priority</label>
        <select id="messagePriority" name="priority">
          <option value="green">Green · normal</option>
          <option value="orange">Orange · important</option>
          <option value="red">Red · urgent</option>
        </select>
        <p class="admin-note">Optional formatting: <code># heading</code>, <code>**bold**</code>, <code>*italic*</code>, <code>- list</code></p>

        <div id="attachmentControls" hidden>
          <label for="attachmentFiles">Attachments (up to 4 files, max 6 MB per file)</label>
          <input id="attachmentFiles" type="file" multiple>
          <div id="attachmentList" class="attachment-list"></div>
        </div>

        <button id="sendButton" class="send-button" type="submit">
          <span id="sendSpinner" class="spinner" aria-hidden="true" hidden></span>
          <span id="sendLabel">Post message</span>
        </button>
        <p id="formStatus" class="form-status" role="status" aria-live="polite"></p>
      </form>
    </section>

    <section aria-labelledby="boardTitle">
      <div class="section-head feed-head">
        <div class="feed-title">
          <span class="section-mark">02</span>
          <h2 id="boardTitle">Latest messages</h2>
        </div>
        <div class="board-actions">
          <a id="exportButton" class="board-action-button" href="/msg-board/api/messages/export.json" download="aredn-messages.json" title="Download all stored messages as JSON">Export Messages</a>
        </div>
      </div>
      <p id="feedInfo" class="feed-info" aria-live="polite">Loading messages</p>
      <form id="searchForm" class="message-search">
        <input id="searchInput" type="search" maxlength="64" placeholder="Search name or message" aria-label="Search name or message">
        <select id="priorityFilter" aria-label="Filter by priority">
          <option value="all">All priorities</option>
          <option value="green">Green</option>
          <option value="orange">Orange</option>
          <option value="red">Red</option>
        </select>
        <button type="submit">Search</button>
        <button id="clearSearchButton" class="admin-secondary" type="button">Clear</button>
      </form>
      <div id="messageList" class="message-list" aria-live="polite"></div>
      <button id="loadMoreButton" class="board-action-button" type="button" hidden>Load more</button>
      <p id="emptyState" class="empty-state" hidden>Loading messages...</p>
    </section>

    <section class="admin-panel" aria-labelledby="adminTitle">
      <div class="section-head">
        <span class="section-mark">03</span>
        <h2 id="adminTitle">Administrator</h2>
      </div>
      <form id="adminLoginForm" class="admin-login">
        <label for="adminPassword">Password</label>
        <input id="adminPassword" type="password" autocomplete="current-password" required>
        <button type="submit">Sign in</button>
      </form>
      <p class="admin-note">For authorized operators. Ask the local deployment contact for access. Login helps prevent unintended changes.</p>
      <div id="adminControls" class="admin-controls" hidden>
        <button id="resetButton" type="button">Reset all messages</button>
        <button id="importButton" class="admin-secondary" type="button">Import Messages</button>
        <button id="formatButton" class="admin-secondary" type="button">Format FFat</button>
        <input id="importFile" type="file" accept="application/json,.json" hidden>
        <button id="logoutButton" class="admin-secondary" type="button">Sign out</button>
      </div>
      <p id="adminStatus" class="admin-status" role="status" aria-live="polite"></p>
    </section>
  </main>

  <script>
    const API_BASE = '/msg-board/api';
    const TIME_SYNC_ENDPOINT = '/api/time/sync';
    const form = document.getElementById('messageForm');
    const authorInput = document.getElementById('author');
    const messageInput = document.getElementById('messageText');
    const messagePriorityInput = document.getElementById('messagePriority');
    const attachmentControls = document.getElementById('attachmentControls');
    const attachmentFiles = document.getElementById('attachmentFiles');
    const attachmentList = document.getElementById('attachmentList');
    const sendButton = document.getElementById('sendButton');
    const sendSpinner = document.getElementById('sendSpinner');
    const sendLabel = document.getElementById('sendLabel');
    const formStatus = document.getElementById('formStatus');
    const messageList = document.getElementById('messageList');
    const emptyState = document.getElementById('emptyState');
    const feedInfo = document.getElementById('feedInfo');
    const searchForm = document.getElementById('searchForm');
    const searchInput = document.getElementById('searchInput');
    const priorityFilter = document.getElementById('priorityFilter');
    const clearSearchButton = document.getElementById('clearSearchButton');
    const loadMoreButton = document.getElementById('loadMoreButton');
    const networkDot = document.getElementById('networkDot');
    const networkText = document.getElementById('networkText');
    const clockSetup = document.getElementById('clockSetup');
    const clockStatus = document.getElementById('clockStatus');
    const clockForm = document.getElementById('clockForm');
    const deviceDateTime = document.getElementById('deviceDateTime');
    const deviceClock = document.getElementById('deviceClock');
    const deviceClockDate = document.getElementById('deviceClockDate');
    const deviceClockSource = document.getElementById('deviceClockSource');
    const adminLoginForm = document.getElementById('adminLoginForm');
    const adminPassword = document.getElementById('adminPassword');
    const adminControls = document.getElementById('adminControls');
    const adminStatus = document.getElementById('adminStatus');
    const importButton = document.getElementById('importButton');
    const formatButton = document.getElementById('formatButton');
    const importFile = document.getElementById('importFile');
    const exportButton = document.getElementById('exportButton');
    const operationDialog = document.getElementById('operationDialog');
    const operationDialogTitle = document.getElementById('operationDialogTitle');
    const operationDialogMessage = document.getElementById('operationDialogMessage');
    const editDialog = document.getElementById('editDialog');
    const editForm = document.getElementById('editForm');
    const editName = document.getElementById('editName');
    const editText = document.getElementById('editText');
    const editPriority = document.getElementById('editPriority');
    const editCancelButton = document.getElementById('editCancelButton');
    const editSaveButton = document.getElementById('editSaveButton');
    const editAttachmentControls = document.getElementById('editAttachmentControls');
    const editAttachmentFiles = document.getElementById('editAttachmentFiles');
    const editAttachmentList = document.getElementById('editAttachmentList');
    const editAttachmentStatus = document.getElementById('editAttachmentStatus');

    let acceptedId = null;
    let retryCount = 0;
    let retryTimer = 0;
    let refreshInProgress = false;
    let clientTimeSyncInProgress = false;
    let deviceClockSet = false;
    let messageSending = false;
    let adminAuthenticated = false;
    let adminStateRequestId = 0;
    let sendButtonLabel = 'Post message';
    let clockEpochMs = 0;
    let clockReceivedAt = 0;
    let loadedMessages = [];
    let boardMessagesLoaded = false;
    let boardReadBusy = false;
    let boardMessageCount = null;
    let latestMessageId = 0;
    let oldestMessageId = 0;
    let moreMessagesAvailable = false;
    let boardRevision = null;
    let boardBootId = null;
    let refreshRequested = false;
    let requestedRefreshMode = 'after';
    let viewGeneration = 0;
    let searchActive = false;
    let searchTerm = '';
    let selectedPriority = 'all';
    let selectedAttachments = [];
    let editAttachments = [];
    let attachmentStorageAvailable = null;
    let attachmentStatusRetryTimer = 0;
    let attachmentRenderGeneration = 0;
    const attachmentDownloads = new Map();
    const expandedAttachments = new Set();
    const loadingAttachments = new Map();
    const invalidAttachmentImages = new Set();
    const MAX_ATTACHMENT_SIZE = 6000000;
    const MAX_ATTACHMENTS = 4;
    const ATTACHMENT_BUSY_RETRY_DELAYS = [250, 500, 1000, 2000, 4000, 4000, 4000, 4000];
    let editDialogResolve = null;
    const POLL_INTERVAL_MS = 30000;
    const POLL_JITTER_MS = 3000;
    const POLL_MIN_DELAY_MS = 1000;
    let pollTimer = 0;
    sendButton.disabled = true;

    function showOperationDialog(title, message) {
      operationDialogTitle.textContent = title;
      operationDialogMessage.textContent = message;
      operationDialog.hidden = false;
    }

    function hideOperationDialog() {
      operationDialog.hidden = true;
    }

    function uploadImportFile(file, totalMessages) {
      return new Promise((resolve, reject) => {
        const request = new XMLHttpRequest();
        request.open('POST', `${API_BASE}/admin/import`);
        request.setRequestHeader('Content-Type', 'application/json');
        request.upload.addEventListener('progress', (event) => {
          if (!event.lengthComputable || totalMessages === 0) return;
          const uploadedMessages = Math.min(
            totalMessages,
            Math.floor((event.loaded / event.total) * totalMessages));
          operationDialogMessage.textContent =
            `Importing messages: ${uploadedMessages} / ${totalMessages}`;
        });
        request.upload.addEventListener('load', () => {
          if (totalMessages > 0) {
            operationDialogMessage.textContent = `Importing messages: ${totalMessages} / ${totalMessages}`;
          }
          window.setTimeout(() => {
            operationDialogMessage.textContent = 'Import is being processed.';
          }, 0);
        });
        request.addEventListener('load', () => {
          resolve(request);
        });
        request.addEventListener('error', () => {
          reject(new Error('Import upload failed'));
        });
        request.send(file);
      });
    }

    // Long-running board operations finish in a worker; poll until the result is available.
    async function waitForJob(statusUrl) {
      let failures = 0;
      for (;;) {
        await new Promise((resolve) => window.setTimeout(resolve, 500));
        try {
          const response = await fetch(statusUrl, { cache: 'no-store' });
          if (response.status === 401) return { state: 'unauthorized' };
          if (!response.ok) throw new Error('Import status failed');
          const status = await response.json();
          failures = 0;
          if (status.state !== 'processing') return status;
        } catch (error) {
          if (++failures >= 20) throw error;
        }
      }
    }

    async function fetchBoardReadWhenAvailable(endpoint, onBusy = null) {
      let retryDelayMs = 250;
      for (;;) {
        const response = await fetch(endpoint, { cache: 'no-store' });
        if (response.status !== 503) return response;
        const error = await response.json().catch(() => null);
        if (!error || error.error !== 'board_busy') return response;
        if (onBusy) onBusy();
        await new Promise((resolve) => window.setTimeout(resolve, retryDelayMs));
        retryDelayMs = Math.min(2000, retryDelayMs * 2);
      }
    }

    async function waitForOtherAdminMutation() {
      operationDialogMessage.textContent =
        'Another administrator is changing the board. This dialog will close when they finish. Your change has not been made; please retry after it closes.';
      const outcome = await waitForJob(`${API_BASE}/admin/message/mutation/status`);
      if (outcome.state === 'unauthorized') {
        setAdminState(false, 'Your admin session has expired.');
        return;
      }
      setAdminError('The other administrator has finished. Your change was not applied; please retry it now.');
    }

    async function exportMessages(event) {
      event.preventDefault();
      if (!window.confirm('The JSON export contains message text only, not attachment files. Continue?')) return;
      showOperationDialog('Exporting messages', 'The board is preparing the complete message archive.');
      try {
        const messages = [];
        let beforeId = 0;
        let storedCount = 0;
        let hasMore = true;
        let snapshotRevision = null;
        let snapshotBootId = null;
        while (hasMore) {
          const endpoint = beforeId === 0
            ? `${API_BASE}/messages?limit=100`
            : `${API_BASE}/messages?before=${beforeId}&limit=100`;
          const response = await fetchBoardReadWhenAvailable(endpoint, () =>
            operationDialogMessage.textContent = 'Waiting for the board operation to finish ...');
          if (!response.ok) {
            throw new Error('Export page failed');
          }
          const page = await response.json();
          if (snapshotRevision === null) {
            snapshotRevision = page.r;
            snapshotBootId = page.b;
          } else if (page.r !== snapshotRevision || page.b !== snapshotBootId) {
            messages.length = 0;
            beforeId = 0;
            storedCount = 0;
            hasMore = true;
            snapshotRevision = null;
            snapshotBootId = null;
            operationDialogMessage.textContent = 'The board changed during export. Restarting.';
            continue;
          }
          storedCount = page.c;
          messages.push(...page.p.map((message) => {
            const exportedMessage = {
              id: message.i,
              date: new Date(message.t * 1000).toISOString(),
              name: message.u,
              text: message.m
            };
            if (message.p && message.p !== 'green') {
              exportedMessage.priority = message.p;
            }
            return exportedMessage;
          }));
          hasMore = page.h;
          if (hasMore) {
            const lastMessage = page.p[page.p.length - 1];
            if (!lastMessage) {
              throw new Error('Export pagination failed');
            }
            beforeId = lastMessage.i;
            operationDialogMessage.textContent =
              `Preparing ${messages.length} of ${storedCount} messages.`;
          }
        }
        const archive = new Blob([JSON.stringify({
          format: 'aredn-message-board',
          message_count: storedCount,
          messages
        }, null, 2) + '\n'], { type: 'application/json' });
        const downloadUrl = URL.createObjectURL(archive);
        const download = document.createElement('a');
        download.href = downloadUrl;
        download.download = 'aredn-messages.json';
        document.body.append(download);
        download.click();
        download.remove();
        window.setTimeout(() => URL.revokeObjectURL(downloadUrl), 1000);
      } catch (error) {
        setAdminError('Export failed. Check the connection and try again.');
      } finally {
        hideOperationDialog();
      }
    }

    function setBusy(busy, label) {
      messageSending = busy;
      sendButton.disabled = busy;
      authorInput.disabled = busy;
      messageInput.disabled = busy;
      messagePriorityInput.disabled = busy;
      attachmentFiles.disabled = busy;
      for (const button of attachmentList.querySelectorAll('button')) button.disabled = busy;
      sendSpinner.hidden = !busy;
      sendButtonLabel = label;
      sendLabel.textContent = sendButtonLabel;
    }

    function setFormStatus(text, isError = false) {
      formStatus.textContent = text;
      formStatus.classList.toggle('error', isError);
    }

    function attachmentId() {
      const bytes = new Uint8Array(16);
      crypto.getRandomValues(bytes);
      return [...bytes].map(value => value.toString(16).padStart(2, '0')).join('');
    }

    function attachmentLabel(name) {
      const safe = name.replace(/[\[\]()\/\\\x00-\x1f\x7f]/g, '_');
      const extensionMatch = safe.match(/(\.[^.]{1,10})$/);
      const extension = extensionMatch === null ? '' : extensionMatch[1];
      const characters = Array.from(safe);
      if (characters.length <= 64) return safe || 'Attachment';
      return characters.slice(0, 64 - Array.from(extension).length).join('') + extension;
    }

    function attachmentMarker(attachment) {
      return `${attachment.image ? '!' : ''}[${attachmentLabel(attachment.name)}](attachment:${attachment.id})`;
    }

    function attachmentUrl(id, part = '', name = '') {
      return `${API_BASE}/attachments/file?id=${id}${part ? `&${part}=1` : ''}` +
        (name ? `&name=${encodeURIComponent(name)}` : '');
    }

    async function fetchStagedAttachment(id, options) {
      const { part, ...fetchOptions } = options;
      for (let retry = 0; ; retry++) {
        const response = await fetch(`${API_BASE}/attachments/staged?id=${id}` +
          (part ? `&part=${part}` : ''), fetchOptions);
        if (response.status !== 503) return { response, busy: false };
        const detail = await response.json().catch(() => ({}));
        if (detail.error !== 'board_busy') return { response, busy: false };
        if (retry >= ATTACHMENT_BUSY_RETRY_DELAYS.length) return { response, busy: true };
        await new Promise(resolve =>
          window.setTimeout(resolve, ATTACHMENT_BUSY_RETRY_DELAYS[retry]));
      }
    }

    async function deleteStagedAttachment(id) {
      const { response, busy } = await fetchStagedAttachment(id, { method: 'DELETE' });
      if (!response.ok) {
        throw new Error(busy ? 'SD storage is still busy' : 'Could not discard staged attachment');
      }
    }

    function formatAttachmentSize(bytes) {
      if (!Number.isSafeInteger(bytes) || bytes < 0) return null;
      if (bytes < 1000) return `${bytes} B`;
      if (bytes < 1000000) return `${(bytes / 1000).toFixed(1)} KB`;
      if (bytes < 1000000000) return `${(bytes / 1000000).toFixed(1)} MB`;
      return `${(bytes / 1000000000).toFixed(1)} GB`;
    }

    function previewFilename(label) {
      const base = label.replace(/\.[^.]+$/, '') || label;
      return `${attachmentLabel(base)}-preview.jpg`;
    }

    function renderAttachmentSelection(attachments = selectedAttachments,
                                       list = attachmentList, input = messageInput) {
      list.replaceChildren();
      for (const attachment of attachments) {
        const row = document.createElement('div');
        row.className = 'attachment-item';
        const label = document.createElement('span');
        label.textContent = attachment.file
          ? `${attachment.name} (${formatAttachmentSize(attachment.file.size)})`
          : attachment.name;
        row.append(label);
        if (attachment.image) {
          const insert = document.createElement('button');
          insert.type = 'button';
          insert.textContent = 'Insert image at cursor';
          insert.addEventListener('click', () => {
            const start = input.selectionStart;
            const end = input.selectionEnd;
            input.setRangeText(attachmentMarker(attachment), start, end, 'end');
            input.dispatchEvent(new Event('input'));
            input.focus();
          });
          row.append(insert);
        }
        const remove = document.createElement('button');
        remove.type = 'button';
        remove.textContent = 'Remove';
        remove.addEventListener('click', async () => {
          attachments.splice(attachments.indexOf(attachment), 1);
          const marker = new RegExp(`!?\\[[^\\]\\n]*\\]\\(attachment:${attachment.id}\\)`, 'g');
          input.value = input.value.replace(marker, '');
          input.dispatchEvent(new Event('input'));
          renderAttachmentSelection(attachments, list, input);
          if (attachment.dataUploaded || attachment.previewUploaded ||
              attachment.dataUploadedUncertain || attachment.previewUploadedUncertain) {
            try {
              await deleteStagedAttachment(attachment.id);
            } catch (error) {
              setFormStatus('Could not remove the temporary attachment; it will be cleaned up on restart.', true);
            }
          }
        });
        row.append(remove);
        list.append(row);
      }
    }

    async function encodeImage(bitmap, maxDimension, maxBytes) {
      let scale = Math.min(1, maxDimension / Math.max(bitmap.width, bitmap.height));
      for (let attempt = 0; attempt < 8; ++attempt) {
        const canvas = document.createElement('canvas');
        canvas.width = Math.max(1, Math.round(bitmap.width * scale));
        canvas.height = Math.max(1, Math.round(bitmap.height * scale));
        const context = canvas.getContext('2d');
        if (!context) throw new Error('Image processing is unavailable');
        context.fillStyle = '#fff';
        context.fillRect(0, 0, canvas.width, canvas.height);
        context.drawImage(bitmap, 0, 0, canvas.width, canvas.height);
        const blob = await new Promise(resolve => canvas.toBlob(resolve, 'image/jpeg', 0.72));
        if (!blob) throw new Error('Could not encode image');
        if (blob.size <= maxBytes) return blob;
        scale *= 0.7;
      }
      throw new Error('Image cannot be made small enough');
    }

    async function addAttachmentFiles(files, attachments) {
      if (files.length + attachments.length > MAX_ATTACHMENTS)
        throw new Error('Select at most 4 attachments.');
      for (const file of files) {
        let image = ['image/jpeg', 'image/png', 'image/webp'].includes(file.type);
        let data = file;
        let name = file.name;
        let preview = null;
        if (image) {
          const resize = window.confirm(
            `Resize "${file.name}" before upload? OK: smaller JPEG (transparency becomes white). Cancel: keep original.`);
          try {
            const bitmap = await createImageBitmap(file);
            try {
              preview = await encodeImage(bitmap, 200, 32 * 1024);
              if (resize) {
                data = await encodeImage(bitmap, 1280, 200 * 1024);
                name = file.name.replace(/\.[^.]*$/, '') + '.jpg';
              }
            } finally {
              bitmap.close();
            }
          } catch (error) {
            if (!window.confirm(`Could not prepare an image preview for "${file.name}". Attach it as a file instead?`))
              throw error;
            image = false;
            data = file;
            name = file.name;
            preview = null;
          }
        }
        if (data.size > MAX_ATTACHMENT_SIZE) {
          throw new Error(`${file.name}: file must be at most 6 MB.`);
        }
        attachments.push({
          id: attachmentId(), name, file: data, preview, image,
          dataUploaded: false, previewUploaded: false
        });
      }
    }

    attachmentFiles.addEventListener('change', async () => {
      const files = [...attachmentFiles.files];
      attachmentFiles.value = '';
      setBusy(true, 'Preparing files');
      try {
        await addAttachmentFiles(files, selectedAttachments);
        renderAttachmentSelection();
        setFormStatus('');
      } catch (error) {
        renderAttachmentSelection();
        setFormStatus(error.message || 'Could not prepare attachment.', true);
      } finally {
        setBusy(false, 'Post message');
      }
    });

    async function uploadAttachments(attachments = selectedAttachments, progress = setFormStatus) {
      for (const attachment of attachments) {
        for (const part of ['data', 'preview']) {
          const blob = part === 'data' ? attachment.file : attachment.preview;
          const flag = part === 'data' ? 'dataUploaded' : 'previewUploaded';
          if (!blob || attachment[flag]) continue;
          progress(`Uploading ${attachment.name}${part === 'preview' ? ' preview' : ''}...`);
          let response;
          for (let retry = 0; ; retry++) {
            try {
              response = await fetch(
                `${API_BASE}/attachments/upload?id=${attachment.id}&part=${part}`,
                { method: 'POST', headers: { 'Content-Type': 'application/octet-stream' }, body: blob });
            } catch (error) {
              attachment[`${flag}Uncertain`] = true;
              throw new Error('Upload status unknown. Retry to check the stored file.');
            }
            if (response.ok) break;
            if (response.status === 409 && attachment[`${flag}Uncertain`]) {
              const { response: check, busy } = await fetchStagedAttachment(
                attachment.id, { method: 'GET', part, cache: 'no-store' });
              if (check.ok && (await check.json()).size === blob.size) {
                attachment[flag] = true;
                attachment[`${flag}Uncertain`] = false;
                break;
              }
              if (busy) {
                throw new Error('SD storage is still busy. Retry to check the stored file.');
              }
            }
            const detail = await response.json().catch(() => ({}));
            if (detail.error !== 'upload_busy' || retry >= ATTACHMENT_BUSY_RETRY_DELAYS.length) {
              throw new Error(`Upload failed: ${detail.error || response.status}`);
            }
            progress(`SD storage is busy; retrying ${attachment.name}...`);
            await new Promise(resolve =>
              window.setTimeout(resolve, ATTACHMENT_BUSY_RETRY_DELAYS[retry]));
          }
          if (attachment[flag]) continue;
          attachment[flag] = true;
          attachment[`${flag}Uncertain`] = false;
        }
      }
    }

    function textWithAttachments(input = messageInput, attachments = selectedAttachments) {
      let text = input.value.trim();
      for (const attachment of attachments) {
        if (!text.includes(`(attachment:${attachment.id})`)) {
          text += `\n\n${attachmentMarker(attachment)}`;
        }
      }
      return text;
    }

    async function refreshAttachmentAvailability() {
      try {
        const response = await fetch(`${API_BASE}/attachments/status`, { cache: 'no-store' });
        if (!response.ok) throw new Error('SD status unavailable');
        const status = await response.json();
        if (typeof status.available !== 'boolean') throw new Error('Invalid SD status');
        attachmentStorageAvailable = status.available;
      } catch (error) {
        console.error('Could not check attachment storage:', error);
        if (!attachmentStatusRetryTimer) {
          attachmentStatusRetryTimer = window.setTimeout(() => {
            attachmentStatusRetryTimer = 0;
            void refreshAttachmentAvailability();
          }, 2000 + Math.random() * 1000);
        }
      }
      attachmentControls.hidden = attachmentStorageAvailable !== true;
      editAttachmentControls.hidden = attachmentStorageAvailable !== true;
      renderMessages(loadedMessages);
    }

    const ATTACHMENT_PROBE_TIMEOUT_MS = 8000;
    const ATTACHMENT_MAX_BROKEN_RESPONSES = 5;
    const ATTACHMENT_MAX_TRANSIENT_FAILURES = 20;

    function attachmentImageRetry(image, isCurrent, onUnavailable, onWaiting) {
      let delay = 500;
      let brokenResponses = 0;
      let transientFailures = 0;
      return async () => {
        if (!isCurrent()) return;
        const source = image.src;
        const stillCurrent = () => isCurrent() && image.src === source;
        console.error('Attachment image failed to load; checking storage:', source);
        onWaiting();
        // An img error does not expose the HTTP status, so probe the URL. Only the
        // status is read; aborting the request keeps the probe from transferring the file.
        let outcome = 'transient';
        const controller = new AbortController();
        const timeout = window.setTimeout(() => controller.abort(), ATTACHMENT_PROBE_TIMEOUT_MS);
        try {
          const response = await fetch(source, { cache: 'no-store', signal: controller.signal });
          if (response.status === 404 || response.status === 415) outcome = 'missing';
          else if (response.status === 503 && (await response.text()) === 'SD storage unavailable') outcome = 'missing';
          else if (response.ok) outcome = 'broken';
        } catch (error) {
          console.error('Could not check attachment image:', error);
        } finally {
          window.clearTimeout(timeout);
          controller.abort();
        }
        if (!stillCurrent()) return;
        if (outcome === 'missing') {
          onUnavailable();
          return;
        }
        // The server answers but the image still fails: interrupted or corrupt data.
        if (outcome === 'broken' && ++brokenResponses >= ATTACHMENT_MAX_BROKEN_RESPONSES) {
          console.error('Attachment image cannot be loaded:', source);
          onUnavailable('invalid');
          return;
        }
        if (outcome === 'transient' && ++transientFailures >= ATTACHMENT_MAX_TRANSIENT_FAILURES) {
          console.error('Attachment image unreachable:', source);
          onUnavailable();
          return;
        }
        const retryDelay = delay + Math.random() * delay * 0.25;
        delay = Math.min(delay * 2, 10000);
        window.setTimeout(() => {
          if (stillCurrent()) image.src = source;
        }, retryDelay);
      };
    }

    function showDownloadState(link, state) {
      const { text, cancel } = state.links.get(link);
      link.textContent = text + state.suffix;
      cancel.hidden = !state.active;
      cancel.disabled = state.controller.signal.aborted;
      if (state.active) link.setAttribute('aria-busy', 'true');
      else link.removeAttribute('aria-busy');
    }

    async function downloadAttachment(link, label, cancel) {
      const url = link.href;
      if (attachmentDownloads.has(url)) return;
      const controller = new AbortController();
      const state = { active: true, suffix: '', controller,
        links: new Map([[link, { text: link.textContent, cancel }]]) };
      attachmentDownloads.set(url, state);
      const update = suffix => {
        state.suffix = suffix;
        for (const element of state.links.keys()) showDownloadState(element, state);
      };
      update(' (starting download...)');
      let delay = 500;
      try {
        for (;;) {
          let blob;
          try {
            const response = await fetch(url, { signal: controller.signal });
            if (controller.signal.aborted) return;
            if (response.ok) {
              update(' (downloading...)');
              if (!response.body || typeof response.body.getReader !== 'function') {
                blob = await response.blob();
              } else {
                const encoding = response.headers.get('Content-Encoding');
                const total = encoding && encoding.toLowerCase() !== 'identity'
                  ? 0 : Number(response.headers.get('Content-Length'));
                const reader = response.body.getReader();
                const chunks = [];
                let received = 0;
                let displayed = '';
                for (;;) {
                  const { done, value } = await reader.read();
                  if (controller.signal.aborted) return;
                  if (done) break;
                  chunks.push(value);
                  received += value.byteLength;
                  const progress = total > 0
                    ? `${Math.min(100, Math.floor(received / total * 100))} %`
                    : `${formatAttachmentSize(received)} downloaded`;
                  if (progress !== displayed) {
                    displayed = progress;
                    update(` (${progress})`);
                  }
                }
                blob = new Blob(chunks, { type: response.headers.get('Content-Type') || '' });
              }
            } else if (response.status < 500) {
              console.error(`Attachment download failed: HTTP ${response.status}`);
              update(` (download failed: ${response.status})`);
              return;
            } else if (response.status === 503 &&
                       (await response.text()) === 'SD storage unavailable') {
              console.error('Attachment storage is unavailable');
              update(' (storage unavailable)');
              return;
            } else if (response.body && !response.bodyUsed) {
              await response.body.cancel();
            }
            if (!response.ok && response.status !== 503)
              console.error(`Attachment download failed: HTTP ${response.status}; retrying`);
          } catch (error) {
            if (controller.signal.aborted) return;
            console.error('Attachment download interrupted:', error);
          }
          if (controller.signal.aborted) return;
          if (blob) {
            update('');
            const objectUrl = URL.createObjectURL(blob);
            const download = document.createElement('a');
            download.href = objectUrl;
            download.download = label;
            document.body.append(download);
            download.click();
            download.remove();
            window.setTimeout(() => URL.revokeObjectURL(objectUrl), 60000);
            return;
          }
          update(' (waiting to download...)');
          await new Promise(resolve => {
            const onAbort = () => {
              window.clearTimeout(timer);
              resolve();
            };
            const timer = window.setTimeout(() => {
              controller.signal.removeEventListener('abort', onAbort);
              resolve();
            }, delay + Math.random() * delay * 0.25);
            controller.signal.addEventListener('abort', onAbort, { once: true });
          });
          if (controller.signal.aborted) return;
          delay = Math.min(delay * 2, 10000);
        }
      } finally {
        state.active = false;
        if (controller.signal.aborted || state.suffix === ' (waiting to download...)') state.suffix = '';
        for (const element of state.links.keys()) showDownloadState(element, state);
        attachmentDownloads.delete(url);
      }
    }

    function setAdminState(authenticated, statusText = '') {
      adminAuthenticated = authenticated;
      adminLoginForm.hidden = authenticated;
      adminControls.hidden = !authenticated;
      clockSetup.hidden = !authenticated;
      adminStatus.textContent = statusText;
      adminStatus.classList.remove('error');
    }

    function setAdminError(text) {
      adminStatus.textContent = text;
      adminStatus.classList.add('error');
    }

    function setNetworkState(online) {
      networkDot.classList.toggle('online', online);
      networkDot.classList.toggle('offline', !online);
      networkText.textContent = online ? 'Service online' : 'Connection lost';
    }

    function renderHeaderClock() {
      if (!deviceClockSet || clockEpochMs === 0) {
        deviceClock.textContent = 'TIME NOT SET';
        deviceClock.removeAttribute('datetime');
        return;
      }

      const currentDate = new Date(clockEpochMs + performance.now() - clockReceivedAt);
      if (Number.isNaN(currentDate.getTime())) {
        deviceClock.textContent = 'TIME NOT SET';
        deviceClock.removeAttribute('datetime');
        return;
      }

      deviceClock.dateTime = currentDate.toISOString();
      deviceClock.textContent = currentDate.toLocaleTimeString('en-GB', {
        hour: '2-digit', minute: '2-digit', second: '2-digit', hour12: false
      });
      deviceClockDate.textContent = currentDate.toLocaleDateString('en-GB', {
        weekday: 'long', day: '2-digit', month: 'long', year: 'numeric'
      });
    }

    function updateClockState(isSet, source, epoch) {
      deviceClockSet = isSet && Number.isFinite(epoch) && epoch > 0;
      sendButton.disabled = messageSending;

      if (deviceClockSet) {
        clockEpochMs = epoch * 1000;
        clockReceivedAt = performance.now();
      } else {
        clockEpochMs = 0;
      }
      renderHeaderClock();

      if (deviceClockSet && source === 'client') {
        deviceClockSource.textContent = 'MESH TIME';
        clockStatus.textContent = 'Device clock synchronized from AREDN mesh clients.';
      } else if (deviceClockSet && source === 'network') {
        deviceClockSource.textContent = 'NETWORK TIME';
        clockStatus.textContent = 'Device clock synchronized with network time.';
      } else if (deviceClockSet) {
        deviceClockSource.textContent = 'MANUALLY SET';
        clockStatus.textContent = 'Device time was set manually. Client time samples can correct it after three distinct mesh clients agree within 10 seconds.';
      } else {
        deviceClockSource.textContent = 'TIME NOT SET';
        deviceClockDate.textContent = 'Awaiting client time';
        clockStatus.textContent = 'Waiting for a client time sample. An administrator can set the device date and time below.';
      }
    }

    function formatLocalDateTime(date) {
      const localDate = new Date(date.getTime() - date.getTimezoneOffset() * 60000);
      return localDate.toISOString().slice(0, 16);
    }

    function appendMarkdownInline(parent, source, imageState) {
      const tokenPattern = /(!?\[[^\]\n]*\]\(attachment:[0-9a-f]{32}\)|\*\*[^*\n]+\*\*|\*[^*\n]+\*|`[^`\n]+`|\[[^\]\n]+\]\(https?:\/\/[^\s)]+\)|https?:\/\/[^\s<]+)/g;
      let position = 0;
      for (const match of source.matchAll(tokenPattern)) {
        const token = match[0];
        const start = match.index;
        if (start > position) {
          parent.append(document.createTextNode(source.slice(position, start)));
        }
        const attachment = token.match(/^(!?)\[([^\]\n]*)\]\(attachment:([0-9a-f]{32})\)$/);
        if (attachment !== null) {
          const label = attachment[2] || 'Attachment';
          const sizeInfo = imageState.attachmentSizes.get(attachment[3]);
          const key = attachment[1]
            ? `${imageState.messageId}:${imageState.index++}:${attachment[3]}` : '';
          const imagePart = expandedAttachments.has(key) && !loadingAttachments.has(key) ? 'image' : 'preview';
          const unavailablePlaceholder = () => {
            const placeholder = document.createElement('span');
            placeholder.className = 'attachment-unavailable';
            placeholder.title = 'Not available on this board right now';
            placeholder.textContent = `📎 ${label} (unavailable)`;
            return placeholder;
          };
          if (attachmentStorageAvailable === null) {
            const placeholder = document.createElement('span');
            placeholder.className = 'attachment-unavailable';
            placeholder.textContent = `📎 ${label} (checking storage)`;
            parent.append(placeholder);
          } else if (!attachmentStorageAvailable) {
            parent.append(unavailablePlaceholder());
          } else if (attachment[1] && invalidAttachmentImages.has(`${attachment[3]}:${imagePart}`)) {
            parent.append(unavailablePlaceholder());
          } else if (attachment[1]) {
            const container = document.createElement('span');
            container.className = 'attachment-image';
            const button = document.createElement('button');
            button.type = 'button';
            let image = document.createElement('img');
            const loadingStatus = document.createElement('span');
            loadingStatus.className = 'attachment-loading-status';
            loadingStatus.setAttribute('role', 'status');
            image.loading = 'lazy';
            let expanded = expandedAttachments.has(key);
            const generation = attachmentRenderGeneration;
            function updateImage(keepSource = false) {
              const showingOriginal = expanded && !loadingAttachments.has(key);
              button.className = showingOriginal ? 'attachment-preview expanded' : 'attachment-preview';
              button.title = `${expanded ? 'Collapse' : 'Expand'} ${label}`;
              button.setAttribute('aria-expanded', String(showingOriginal));
              image.alt = label;
              if (!keepSource) {
                image.src = attachmentUrl(attachment[3], showingOriginal ? 'image' : 'preview',
                                          showingOriginal ? label : previewFilename(label));
              }
            }
            function watchVisibleImage(visibleImage) {
              visibleImage.addEventListener('error', attachmentImageRetry(
                visibleImage, () => generation === attachmentRenderGeneration && image === visibleImage,
                reason => {
                  if (reason === 'invalid') {
                    const part = visibleImage.src.includes('preview=1') ? 'preview' : 'image';
                    invalidAttachmentImages.add(`${attachment[3]}:${part}`);
                  }
                  container.replaceWith(unavailablePlaceholder());
                },
                () => { visibleImage.alt = `Could not load ${label}; retrying...`; }));
              visibleImage.addEventListener('load', () => { visibleImage.alt = label; });
            }
            watchVisibleImage(image);
            updateImage();
            button.append(image);
            function loadOriginal() {
              let state = loadingAttachments.get(key);
              const start = !state;
              if (start) {
                state = { image: new Image(), waiting: false, view: null };
                loadingAttachments.set(key, state);
              }
              state.image.alt = label;
              button.replaceChildren(state.image);
              button.classList.add('expanded');
              button.classList.add('loading');
              button.setAttribute('aria-expanded', 'true');
              button.setAttribute('aria-busy', 'true');
              const showWaiting = () => {
                button.title = `Waiting to load ${label}`;
                loadingStatus.textContent = 'Waiting to load image; retrying...';
              };
              state.view = {
                finish() {
                  image = state.image;
                  watchVisibleImage(image);
                  button.replaceChildren(image);
                  button.removeAttribute('aria-busy');
                  loadingStatus.textContent = '';
                  updateImage(true);
                },
                unavailable() {
                  expanded = false;
                  button.replaceChildren(image);
                  button.classList.remove('loading');
                  button.removeAttribute('aria-busy');
                  updateImage(true);
                  button.title = `Original ${label} unavailable`;
                  loadingStatus.textContent = `Original ${label} unavailable`;
                },
                waiting: showWaiting
              };
              if (state.waiting) showWaiting();
              else {
                button.title = `Cancel loading ${label}`;
                loadingStatus.textContent = 'Loading image...';
              }
              if (start) {
                state.image.addEventListener('load', () => {
                  if (loadingAttachments.get(key) !== state) return;
                  loadingAttachments.delete(key);
                  if (state.view) state.view.finish();
                });
                state.image.addEventListener('error', attachmentImageRetry(
                  state.image, () => loadingAttachments.get(key) === state,
                  reason => {
                    if (reason === 'invalid') invalidAttachmentImages.add(`${attachment[3]}:image`);
                    expandedAttachments.delete(key);
                    loadingAttachments.delete(key);
                    if (state.view) state.view.unavailable();
                  },
                  () => {
                    state.waiting = true;
                    if (state.view) state.view.waiting();
                  }));
                state.image.src = attachmentUrl(attachment[3], 'image', label);
              }
            }
            button.addEventListener('click', () => {
              expanded = !expanded;
              if (expanded && invalidAttachmentImages.has(`${attachment[3]}:image`)) {
                expanded = false;
                button.title = `Original ${label} unavailable`;
                loadingStatus.textContent = `Original ${label} unavailable`;
                return;
              }
              if (expanded) {
                expandedAttachments.add(key);
                loadOriginal();
              } else {
                expandedAttachments.delete(key);
                const state = loadingAttachments.get(key);
                loadingAttachments.delete(key);
                if (state) {
                  state.image.removeAttribute('src');
                  button.replaceChildren(image);
                }
                button.classList.remove('loading');
                button.removeAttribute('aria-busy');
                loadingStatus.textContent = '';
                updateImage();
              }
            });
            if (loadingAttachments.has(key)) loadOriginal();
            container.append(button);
            if (sizeInfo !== undefined) {
              const sizes = [];
              const previewSize = formatAttachmentSize(sizeInfo.previewSize);
              const originalSize = formatAttachmentSize(sizeInfo.size);
              if (previewSize !== null) sizes.push(`preview: ${previewSize}`);
              if (originalSize !== null) sizes.push(`original: ${originalSize}`);
              if (sizes.length !== 0) {
                const caption = document.createElement('span');
                caption.className = 'attachment-caption';
                caption.textContent = sizes.join(' · ');
                container.append(caption);
              }
            }
            container.append(loadingStatus);
            parent.append(container);
          } else {
            const link = document.createElement('a');
            link.href = attachmentUrl(attachment[3], '', label);
            link.download = label;
            const size = formatAttachmentSize(sizeInfo?.size);
            link.textContent = size === null ? label : `${label} (${size})`;
            const cancel = document.createElement('button');
            cancel.type = 'button';
            cancel.className = 'attachment-download-cancel';
            cancel.textContent = 'Cancel';
            cancel.setAttribute('aria-label', `Cancel download of ${label}`);
            cancel.hidden = true;
            cancel.addEventListener('click', () => {
              const state = attachmentDownloads.get(link.href);
              if (state) state.controller.abort();
            });
            const downloadState = attachmentDownloads.get(link.href);
            if (downloadState) {
              downloadState.links.set(link, { text: link.textContent, cancel });
              showDownloadState(link, downloadState);
            }
            link.addEventListener('click', event => {
              event.preventDefault();
              void downloadAttachment(link, label, cancel);
            });
            parent.append(link, cancel);
          }
        } else if (token.startsWith('**') && token.endsWith('**')) {
          const element = document.createElement('strong');
          element.textContent = token.slice(2, -2);
          parent.append(element);
        } else if (token.startsWith('*') && token.endsWith('*')) {
          const element = document.createElement('em');
          element.textContent = token.slice(1, -1);
          parent.append(element);
        } else if (token.startsWith('`') && token.endsWith('`')) {
          const element = document.createElement('code');
          element.textContent = token.slice(1, -1);
          parent.append(element);
        } else {
          const linkMatch = token.match(/^\[([^\]]+)\]\((https?:\/\/[^\s)]+)\)$/);
          const url = linkMatch === null ? token : linkMatch[2];
          const element = document.createElement('a');
          element.href = url;
          element.target = '_blank';
          element.rel = 'noopener noreferrer';
          element.textContent = linkMatch === null ? url : linkMatch[1];
          parent.append(element);
        }
        position = start + token.length;
      }
      if (position < source.length) {
        parent.append(document.createTextNode(source.slice(position)));
      }
    }

    function renderMarkdown(source, messageId = '', attachments = []) {
      const fragment = document.createDocumentFragment();
      const lines = source.replace(/\r\n?/g, '\n').split('\n');
      const attachmentSizes = new Map(attachments.map((attachment) => [attachment.id, attachment]));
      const imageState = { messageId, index: 0, attachmentSizes };
      let paragraph = null;
      let list = null;

      const finishParagraph = () => {
        paragraph = null;
      };

      const finishList = () => {
        list = null;
      };

      for (const line of lines) {
        const headingMatch = line.match(/^(#{1,3})\s+(.+)$/);
        const listMatch = line.match(/^\s*-\s+(.+)$/);
        if (headingMatch !== null) {
          finishParagraph();
          finishList();
          const heading = document.createElement(`h${headingMatch[1].length}`);
          appendMarkdownInline(heading, headingMatch[2], imageState);
          fragment.append(heading);
        } else if (listMatch !== null) {
          finishParagraph();
          if (list === null) {
            list = document.createElement('ul');
            fragment.append(list);
          }
          const item = document.createElement('li');
          appendMarkdownInline(item, listMatch[1], imageState);
          list.append(item);
        } else if (line.trim() === '') {
          finishParagraph();
          finishList();
        } else {
          finishList();
          if (paragraph === null) {
            paragraph = document.createElement('p');
            fragment.append(paragraph);
          } else {
            paragraph.append(document.createElement('br'));
          }
          appendMarkdownInline(paragraph, line, imageState);
        }
      }
      return fragment;
    }

    function renderMessages(messages) {
      attachmentRenderGeneration++;
      for (const state of loadingAttachments.values()) state.view = null;
      for (const state of attachmentDownloads.values()) state.links.clear();
      messageList.replaceChildren();
      updateEmptyState(messages);

      for (const message of messages) {
        const article = document.createElement('article');
        const priority = message.p || 'green';
        article.className = `message priority-${priority}`;

        const meta = document.createElement('div');
        meta.className = 'message-meta';
        const author = document.createElement('span');
        author.className = 'message-name';
        author.textContent = message.u;
        if (priority !== 'green') {
          const priorityLabel = document.createElement('span');
          priorityLabel.className = `message-priority message-priority-${priority}`;
          priorityLabel.textContent = priority;
          priorityLabel.setAttribute('aria-label', `Priority ${priority}`);
          author.append(' · ', priorityLabel);
        }
        const age = document.createElement('time');
        age.className = 'message-age';
        const messageDate = new Date(message.t * 1000);
        age.dateTime = messageDate.toISOString();
        age.textContent = messageDate.toLocaleString();
        meta.append(author, age);

        const text = document.createElement('div');
        text.className = 'message-text';
        text.append(renderMarkdown(message.m, message.i, message.a));
        article.append(meta, text);
        if (adminAuthenticated) {
          const actions = document.createElement('div');
          actions.className = 'message-admin-actions';
          const editButton = document.createElement('button');
          editButton.type = 'button';
          editButton.textContent = 'Edit';
          editButton.addEventListener('click', () => editMessage(message));
          const deleteButton = document.createElement('button');
          deleteButton.type = 'button';
          deleteButton.textContent = 'Delete';
          deleteButton.addEventListener('click', () => deleteMessage(message.i));
          actions.append(editButton, deleteButton);
          article.append(actions);
        }
        messageList.append(article);
      }
    }

    function updateEmptyState(messages) {
      emptyState.hidden = messages.length !== 0;
      if (emptyState.hidden) return;
      if (boardReadBusy) {
        emptyState.textContent = 'The board is busy; waiting for messages...';
      } else if (!boardMessagesLoaded) {
        emptyState.textContent = 'Loading messages...';
      } else if (boardMessageCount === 0) {
        emptyState.textContent = 'No messages yet. Post the first one.';
      } else {
        emptyState.textContent = 'No messages match the current filters.';
      }
    }

    function mergeMessages(messages, replaceAll) {
      const messageMap = new Map(replaceAll ? [] : loadedMessages.map((message) => [message.i, message]));
      for (const message of messages) {
        messageMap.set(message.i, message);
      }
      loadedMessages = [...messageMap.values()].sort((left, right) => right.i - left.i);
      latestMessageId = loadedMessages.length === 0 ? 0 : loadedMessages[0].i;
      oldestMessageId = loadedMessages.length === 0
        ? 0
        : loadedMessages[loadedMessages.length - 1].i;
      renderMessages(loadedMessages);
    }

    function updateLoadMoreState() {
      loadMoreButton.hidden = !moreMessagesAvailable;
      loadMoreButton.disabled = refreshInProgress;
    }

    async function refreshAdminState() {
      const requestId = ++adminStateRequestId;
      try {
        const response = await fetch(`${API_BASE}/admin/status`, { cache: 'no-store' });
        const data = await response.json();
        if (requestId === adminStateRequestId) {
          setAdminState(data.authenticated);
        }
      } catch (error) {
        if (requestId === adminStateRequestId) {
          setAdminState(false);
        }
      }
    }

    function attachmentsInText(text) {
      const attachments = [];
      const pattern = /(!?)\[([^\]\n]*)\]\(attachment:([0-9a-f]{32})\)/g;
      for (const match of text.matchAll(pattern)) {
        if (!attachments.some(attachment => attachment.id === match[3])) {
          attachments.push({ id: match[3], name: match[2], image: match[1] === '!' });
        }
      }
      return attachments;
    }

    function setEditBusy(busy) {
      editName.disabled = busy;
      editText.disabled = busy;
      editPriority.disabled = busy;
      editAttachmentFiles.disabled = busy;
      editSaveButton.disabled = busy;
      editCancelButton.disabled = busy;
      for (const button of editAttachmentList.querySelectorAll('button')) button.disabled = busy;
    }

    editAttachmentFiles.addEventListener('change', async () => {
      const files = [...editAttachmentFiles.files];
      editAttachmentFiles.value = '';
      setEditBusy(true);
      try {
        await addAttachmentFiles(files, editAttachments);
        editAttachmentStatus.textContent = '';
      } catch (error) {
        editAttachmentStatus.textContent = error.message || 'Could not prepare attachment.';
      } finally {
        renderAttachmentSelection(editAttachments, editAttachmentList, editText);
        setEditBusy(false);
      }
    });

    function openEditDialog(message) {
      editName.value = message.u;
      editText.value = message.m;
      editPriority.value = message.p || 'green';
      editAttachments = attachmentsInText(message.m);
      editAttachmentStatus.textContent = '';
      renderAttachmentSelection(editAttachments, editAttachmentList, editText);
      editDialog.hidden = false;
      editName.focus();
      return new Promise((resolve) => {
        editDialogResolve = resolve;
      });
    }

    function closeEditDialog(result) {
      editDialog.hidden = true;
      if (editDialogResolve !== null) {
        const resolve = editDialogResolve;
        editDialogResolve = null;
        resolve(result);
      }
    }

    async function discardStagedAttachments(attachments) {
      let failed = false;
      for (const attachment of attachments) {
        if (!attachment.dataUploaded && !attachment.previewUploaded &&
            !attachment.dataUploadedUncertain && !attachment.previewUploadedUncertain) continue;
        try {
          await deleteStagedAttachment(attachment.id);
          attachment.dataUploaded = false;
          attachment.previewUploaded = false;
          attachment.dataUploadedUncertain = false;
          attachment.previewUploadedUncertain = false;
        } catch (error) {
          failed = true;
        }
      }
      if (failed)
        setAdminError('Could not remove a temporary attachment; it will be cleaned up on restart.');
    }

    async function editMessage(message) {
      const values = await openEditDialog(message);
      if (values === null) return;
      const attachmentsToDiscard = editAttachments;
      showOperationDialog('Saving message', 'The board is writing the updated message.');
      try {
        const response = await fetch(`${API_BASE}/admin/message?id=${message.i}`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: new URLSearchParams({
            name: values.name.trim(),
            text: values.text.trim(),
            priority: values.priority
          })
        });
        if (response.status === 401) {
          await discardStagedAttachments(attachmentsToDiscard);
          setAdminState(false, 'Your admin session has expired.');
          return;
        }
        if (response.status === 409) {
          const data = await response.json().catch(() => ({}));
          await discardStagedAttachments(attachmentsToDiscard);
          if (data.error === 'board_busy') {
            await waitForOtherAdminMutation();
          } else {
            setAdminError('The board is busy with another operation. Please try again.');
          }
          return;
        }
        if (response.status === 202) {
          const outcome = await waitForJob(`${API_BASE}/admin/message/mutation/status`);
          if (outcome.state === 'unauthorized') {
            setAdminState(false, 'Your admin session has expired.');
            return;
          }
          if (outcome.state !== 'done') {
            if (outcome.state !== 'unauthorized')
              await discardStagedAttachments(attachmentsToDiscard);
            setAdminError('The message could not be edited.');
            return;
          }
        }
        if (!response.ok) {
          await discardStagedAttachments(attachmentsToDiscard);
          setAdminError('The message could not be edited.');
          return;
        }
        await refreshMessages(searchActive ? 'search' : 'full');
        adminStatus.textContent = 'Message updated.';
      } catch (error) {
        setAdminError('The message could not be edited. Check the connection.');
      } finally {
        hideOperationDialog();
      }
    }

    editForm.addEventListener('submit', async (event) => {
      event.preventDefault();
      const text = textWithAttachments(editText, editAttachments);
      if (new TextEncoder().encode(text).length > 1024) {
        editAttachmentStatus.textContent = 'Message and attachment references exceed 1024 UTF-8 bytes.';
        return;
      }
      setEditBusy(true);
      try {
        await uploadAttachments(editAttachments, message => editAttachmentStatus.textContent = message);
        closeEditDialog({ name: editName.value, text, priority: editPriority.value });
      } catch (error) {
        editAttachmentStatus.textContent = error.message || 'Could not upload attachment.';
      } finally {
        setEditBusy(false);
      }
    });

    editCancelButton.addEventListener('click', async () => {
      await discardStagedAttachments(editAttachments);
      closeEditDialog(null);
    });

    async function deleteMessage(id) {
      if (!window.confirm('Delete this message?')) return;
      showOperationDialog('Deleting message', 'The board is safely deleteing the message from its message store.');
      try {
        const response = await fetch(`${API_BASE}/admin/message?id=${id}`, { method: 'DELETE' });
        if (response.status === 401) {
          setAdminState(false, 'Your admin session has expired.');
          return;
        }
        if (response.status === 409) {
          const data = await response.json().catch(() => ({}));
          if (data.error === 'board_busy') {
            await waitForOtherAdminMutation();
          } else {
            setAdminError('The board is busy with another operation. Please try again.');
          }
          return;
        }
        if (response.status === 202) {
          const outcome = await waitForJob(`${API_BASE}/admin/message/mutation/status`);
          if (outcome.state === 'unauthorized') {
            setAdminState(false, 'Your admin session has expired.');
            return;
          }
          if (outcome.state !== 'done') {
            setAdminError('The message could not be deleted.');
            return;
          }
        }
        if (!response.ok) {
          setAdminError('The message could not be deleted.');
          return;
        }
        await refreshMessages(searchActive ? 'search' : 'full');
        adminStatus.textContent = 'Message deleted.';
      } catch (error) {
        setAdminError('The message could not be deleted. Check the connection.');
      } finally {
        hideOperationDialog();
      }
    }

    async function synchronizeDeviceTime() {
      if (clientTimeSyncInProgress) return;
      clientTimeSyncInProgress = true;
      try {
        const response = await fetch(TIME_SYNC_ENDPOINT, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: new URLSearchParams({ epoch: String(Math.floor(Date.now() / 1000)) })
        });
        if (!response.ok) {
          const data = await response.json().catch(() => ({}));
          throw new Error(data.error || `HTTP ${response.status}`);
        }
      } catch (error) {
        console.error(`Device clock synchronization failed: ${
          error instanceof Error ? error.message : String(error)
        }`);
      } finally {
        clientTimeSyncInProgress = false;
      }
    }

    async function refreshMessages(mode = 'after') {
      if (refreshInProgress) {
        refreshRequested = true;
        if (mode === 'latest' ||
            (requestedRefreshMode !== 'latest' && (mode === 'full' || mode === 'search'))) {
          requestedRefreshMode = mode;
        }
        return;
      }
      refreshInProgress = true;
      const requestGeneration = viewGeneration;
      updateLoadMoreState();
      try {
        const isIncremental = mode === 'after' && latestMessageId !== 0;
        const priorityQuery = selectedPriority === 'all'
          ? '' : `&priority=${encodeURIComponent(selectedPriority)}`;
        // Reporting both values lets the device detect missed edits and restarts.
        const revisionQuery = boardRevision === null || boardBootId === null
          ? ''
          : `&rev=${boardRevision}&boot=${encodeURIComponent(boardBootId)}`;
        let endpoint = `${API_BASE}/messages?limit=50${priorityQuery}`;
        if (mode === 'search') {
          endpoint = `${API_BASE}/messages?search=${encodeURIComponent(searchTerm)}&limit=50${priorityQuery}`;
        } else if (mode === 'full') {
          endpoint = `${API_BASE}/messages?limit=50${priorityQuery}`;
        } else if (isIncremental) {
          endpoint = `${API_BASE}/messages?after=${latestMessageId}&limit=50${priorityQuery}`;
        } else if (mode === 'before' && oldestMessageId !== 0) {
          endpoint = `${API_BASE}/messages?before=${oldestMessageId}&limit=50` +
            (searchActive ? `&search=${encodeURIComponent(searchTerm)}` : '') + priorityQuery;
        }
        endpoint += revisionQuery;
        const response = await fetchBoardReadWhenAvailable(endpoint, () => {
          if (requestGeneration !== viewGeneration) return;
          boardReadBusy = true;
          feedInfo.textContent = 'The board is busy; waiting for messages...';
          updateEmptyState(loadedMessages);
        });
        if (!response.ok) throw new Error('Board unavailable');
        const data = await response.json();
        if (requestGeneration !== viewGeneration) {
          return;
        }
        boardReadBusy = false;
        boardMessagesLoaded = true;
        boardMessageCount = data.c;
        const revisionChanged = boardRevision !== null &&
          (data.r !== boardRevision || data.b !== boardBootId);
        if (revisionChanged) invalidAttachmentImages.clear();
        if (revisionChanged && data.f && mode !== 'full' && mode !== 'search') {
          refreshInProgress = false;
          updateLoadMoreState();
          await refreshMessages(mode === 'search' ? 'search' : 'full');
          return;
        }
        boardRevision = data.r;
        boardBootId = data.b;
        const appendPage = mode === 'before';
        mergeMessages(data.p, !appendPage &&
          (mode === 'full' || mode === 'search' || !isIncremental));
        moreMessagesAvailable = isIncremental ? moreMessagesAvailable : data.h;
        updateLoadMoreState();
        updateClockState(data.v, data.s, data.e);
        const filterLabel = selectedPriority === 'all' ? '' : ` · ${selectedPriority}`;
        feedInfo.textContent = searchActive
          ? `Search results for "${searchTerm}"${filterLabel} · ${loadedMessages.length}${data.h ? '+' : ''} matches`
          : `${loadedMessages.length} shown${filterLabel} · ${data.c} stored posts`;
        setNetworkState(true);

        if (acceptedId !== null && loadedMessages.some((message) => message.i === acceptedId)) {
          acceptedId = null;
          clearTimeout(retryTimer);
          form.reset();
          selectedAttachments = [];
          renderAttachmentSelection();
          document.getElementById('characterCount').textContent = '0 / 1024';
          setBusy(false, 'Post message');
          setFormStatus('Your message is now on the board.');
        }
      } catch (error) {
        boardReadBusy = false;
        setNetworkState(false);
        feedInfo.textContent = 'Could not load messages.';
        if (!boardMessagesLoaded) updateEmptyState(loadedMessages);
      } finally {
        const followUpRequested = refreshRequested;
        const followUpMode = requestedRefreshMode;
        refreshRequested = false;
        requestedRefreshMode = 'after';
        refreshInProgress = false;
        updateLoadMoreState();
        if (followUpRequested) {
          void refreshMessages(followUpMode);
        }
      }
    }

    function requestRefresh(mode = searchActive ? 'search' : 'after') {
      return refreshMessages(mode);
    }

    function scheduleNextPoll() {
      const jitterMs = Math.random() * 2 * POLL_JITTER_MS - POLL_JITTER_MS;
      const delayMs = Math.max(POLL_MIN_DELAY_MS, POLL_INTERVAL_MS + jitterMs);
      pollTimer = window.setTimeout(async () => {
        pollTimer = 0;
        if (!document.hidden) {
          await synchronizeDeviceTime();
          await requestRefresh();
        }
        scheduleNextPoll();
      }, delayMs);
    }

    async function loadMoreMessages() {
      await refreshMessages('before');
    }

    function watchAcceptedMessage() {
      if (acceptedId === null) return;
      requestRefresh();
    }

    async function submitMessage() {
      try {
        const text = textWithAttachments();
        if (new TextEncoder().encode(text).length > 1024) {
          setBusy(false, 'Post message');
          setFormStatus('Message and attachment references exceed 1024 UTF-8 bytes.', true);
          return;
        }
        await uploadAttachments();
        const response = await fetch(`${API_BASE}/messages`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: new URLSearchParams({
            name: authorInput.value.trim(),
            text,
            priority: messagePriorityInput.value
          })
        });

        let submitError = null;
        if (response.status === 503) {
          submitError = await response.json().catch(() => ({}));
        }
        const waitForBoard = submitError !== null && submitError.error === 'board_busy';
        if (response.status === 429 || waitForBoard) {
          retryCount += 1;
          const delay = Math.min(8000, 1000 * (2 ** Math.min(retryCount - 1, 3))) + Math.random() * 400;
          setBusy(true, waitForBoard ? 'Waiting for board' : 'Waiting for space');
          setFormStatus(waitForBoard
            ? 'An administrator is changing the board. Your text is saved here; retrying shortly.'
            : 'Many messages at once. Your text is saved here; retrying in a few seconds.');
          retryTimer = setTimeout(submitMessage, delay);
          return;
        }

        if (response.status !== 202) {
          const data = submitError || await response.json().catch(() => ({}));
          setBusy(false, 'Try again');
          setFormStatus(data.error === 'too_long'
            ? 'The name or message is too long.'
            : data.error === 'board_full'
              ? 'The message board is full. Delete an older message before posting again.'
              : 'The message was not accepted. Your text is still in the form.', true);
          return;
        }

        const data = await response.json();
        acceptedId = data.id;
        retryCount = 0;
        setBusy(true, 'Posting');
        setFormStatus('Accepted. Waiting for your post to appear on the board.');
        watchAcceptedMessage();
      } catch (error) {
        setBusy(false, 'Try again');
        setFormStatus(error.message || 'No response received. Check the board before submitting again.', true);
      }
    }

    form.addEventListener('submit', (event) => {
      event.preventDefault();
      if (acceptedId !== null || messageSending) return;
      retryCount = 0;
      setBusy(true, 'Sending');
      setFormStatus('');
      submitMessage();
    });

    messageInput.addEventListener('input', () => {
      document.getElementById('characterCount').textContent = `${messageInput.value.length} / 1024`;
    });

    function resetMessageView() {
      loadedMessages = [];
      latestMessageId = 0;
      oldestMessageId = 0;
      moreMessagesAvailable = false;
      renderMessages(loadedMessages);
      updateLoadMoreState();
    }

    searchForm.addEventListener('submit', (event) => {
      event.preventDefault();
      const value = searchInput.value.trim();
      if (value.length === 0) {
        clearSearchButton.click();
        return;
      }
      searchTerm = value;
      searchActive = true;
      ++viewGeneration;
      resetMessageView();
      requestRefresh('search');
    });

    clearSearchButton.addEventListener('click', () => {
      ++viewGeneration;
      searchActive = false;
      searchTerm = '';
      searchInput.value = '';
      resetMessageView();
      requestRefresh('latest');
    });

    priorityFilter.addEventListener('change', () => {
      selectedPriority = priorityFilter.value;
      ++viewGeneration;
      resetMessageView();
      requestRefresh(searchActive ? 'search' : 'latest');
    });

    exportButton.addEventListener('click', exportMessages);
    loadMoreButton.addEventListener('click', loadMoreMessages);
    document.addEventListener('visibilitychange', () => {
      if (!document.hidden) {
        requestRefresh(searchActive ? 'search' : 'full');
      }
    });
    adminLoginForm.addEventListener('submit', async (event) => {
      event.preventDefault();
      const response = await fetch(`${API_BASE}/admin/login`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams({ password: adminPassword.value })
      });
      if (!response.ok) {
        setAdminError(response.status === 429
          ? 'Too many failed attempts. Try again in a minute.'
          : 'Invalid administrator password.');
        return;
      }
      adminPassword.value = '';
      ++adminStateRequestId;
      setAdminState(true, 'Administrator mode enabled.');
      await refreshMessages();
    });

    document.getElementById('logoutButton').addEventListener('click', async () => {
      await fetch(`${API_BASE}/admin/logout`, { method: 'POST' });
      ++adminStateRequestId;
      setAdminState(false, 'Signed out.');
      await refreshMessages();
    });

    document.getElementById('resetButton').addEventListener('click', async () => {
      if (!window.confirm('Delete all messages permanently?')) return;
      showOperationDialog('Resetting message board', 'The board is creating an empty validated store.');
      try {
        const response = await fetch(`${API_BASE}/admin/messages`, { method: 'DELETE' });
        if (!response.ok) {
          setAdminError('The message board could not be reset.');
          return;
        }
        await refreshMessages('full');
        adminStatus.textContent = 'All messages deleted.';
      } catch (error) {
        setAdminError('The message board could not be reset. Check the connection.');
      } finally {
        hideOperationDialog();
      }
    });

    importButton.addEventListener('click', () => importFile.click());
    importFile.addEventListener('change', async () => {
      const file = importFile.files[0];
      importFile.value = '';
      if (!file || !window.confirm('Replace all messages with this import?')) return;
      adminStatus.textContent = 'Importing messages.';
      showOperationDialog('Importing messages', 'The board is validating and installing the imported store.');
      try {
        let totalMessages = 0;
        try {
          const archive = JSON.parse(await file.text());
          totalMessages = Array.isArray(archive.messages) ? archive.messages.length : 0;
        } catch (error) {
        }
        if (totalMessages > 0) {
          operationDialogMessage.textContent = `Importing messages: 0 / ${totalMessages}`;
        }
        let response;
        try {
          response = await uploadImportFile(file, totalMessages);
        } catch (error) {
          setAdminError('Import may have completed, but the connection was lost.');
          return;
        }
        if (response.status === 401) {
          setAdminState(false, 'Your admin session has expired.');
          return;
        }
        if (response.status < 200 || response.status >= 300) {
          const responseText = response.responseText;
          let reason = responseText;
          try {
            const error = JSON.parse(responseText);
            reason = error.reason || error.error || responseText;
          } catch (error) {
          }
          const detail = reason ? ` (${reason})` : '';
          setAdminError(`Import failed${detail}.`);
          return;
        }
        if (response.status === 202) {
          const outcome = await waitForJob(`${API_BASE}/admin/import/status`);
          if (outcome.state === 'unauthorized') {
            setAdminState(false, 'Your admin session has expired.');
            return;
          }
          if (outcome.state !== 'done') {
            const detail = outcome.reason ? ` (${outcome.reason})` : '';
            setAdminError(`Import failed${detail}.`);
            return;
          }
        }
        adminStatus.textContent = 'Messages imported.';
        try {
          await refreshMessages('full');
        } catch (error) {
          setAdminError('Messages imported, but the board display could not be refreshed.');
        }
      } catch (error) {
        setAdminError('Import status could not be determined.');
      } finally {
        hideOperationDialog();
      }
    });

    formatButton.addEventListener('click', async () => {
      if (!window.confirm(
        'This will permanently delete every file on the FFat volume, including all messages. The board will not respond for up to two minutes. Continue?'
      )) return;

      let challenge;
      try {
        const prepareResponse = await fetch(`${API_BASE}/admin/format/prepare`, { method: 'POST' });
        if (prepareResponse.status === 401) {
          setAdminState(false, 'Your admin session has expired.');
          return;
        }
        if (!prepareResponse.ok) {
          setAdminError('The FFat recovery confirmation could not be started.');
          return;
        }
        challenge = (await prepareResponse.json()).challenge;
      } catch (error) {
        setAdminError('The FFat recovery confirmation could not be started.');
        return;
      }

      const confirmation = window.prompt(
        'This is a full FFat reset. Type FORMAT FFAT exactly to continue.'
      );
      if (confirmation !== 'FORMAT FFAT' ||
          !window.confirm('Final confirmation: format FFat and delete all messages now?')) {
        adminStatus.textContent = 'FFat formatting canceled.';
        return;
      }

      showOperationDialog('Formatting FFat', 'The whole FFat partition is being erased and recreated. This can take up to two minutes; do not power off the board.');
      try {
        const response = await fetch(`${API_BASE}/admin/format`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: new URLSearchParams({ challenge, confirmation })
        });
        if (response.status === 401) {
          setAdminState(false, 'Your admin session has expired.');
          return;
        }
        if (!response.ok) {
          setAdminError('FFat formatting failed. The message store may be unavailable; check the board before retrying.');
          return;
        }
        await refreshMessages('full');
        adminStatus.textContent = 'FFat formatted; all messages deleted.';
      } catch (error) {
        setAdminError('FFat formatting status could not be determined.');
      } finally {
        hideOperationDialog();
      }
    });

    deviceDateTime.value = formatLocalDateTime(new Date());

    clockForm.addEventListener('submit', async (event) => {
      event.preventDefault();
      const selectedTime = new Date(deviceDateTime.value);
      if (Number.isNaN(selectedTime.getTime())) {
        clockStatus.textContent = 'Enter a valid local date and time.';
        return;
      }

      const body = new URLSearchParams({ epoch: String(Math.floor(selectedTime.getTime() / 1000)) });
      try {
        const response = await fetch(`${API_BASE}/time`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body
        });
        if (response.status === 401) {
          setAdminState(false, 'Your admin session has expired.');
          return;
        }
        if (!response.ok) {
          const data = await response.json().catch(() => ({}));
          throw new Error(data.error === 'clock_busy'
            ? 'The device clock is busy. Try again in a moment.'
            : 'Could not set device time.');
        }
        await refreshMessages();
      } catch (error) {
        clockStatus.textContent = `${error.message} Check the connection and try again.`;
      }
    });

    refreshAdminState();
    refreshAttachmentAvailability();
    synchronizeDeviceTime().then(() => refreshMessages()).then(scheduleNextPoll);
    setInterval(renderHeaderClock, 1000);
  </script>
</body>
</html>
)AREDNHTML";