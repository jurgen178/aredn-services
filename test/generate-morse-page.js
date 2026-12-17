const fs = require('node:fs');
const path = require('node:path');

const root = path.join(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'morse-playground.html'), 'utf8');
const delimiter = 'AREDN_MORSE';
if (html.includes(`)${delimiter}"`)) throw new Error('HTML contains the C++ raw string delimiter');
const header = `#pragma once\n\n#include <Arduino.h>\n\n// Generated from morse-playground.html by test/generate-morse-page.js.\nstatic const char MORSE_PLAYGROUND_PAGE[] PROGMEM = R"${delimiter}(${html})${delimiter}";\n`;
fs.writeFileSync(path.join(root, 'MorsePlaygroundPage.h'), header);
