const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const source = fs.readFileSync(path.join(__dirname, '../Tweak.xm'), 'utf8');
const start = source.indexOf('glyphs=@{');
const end = source.indexOf('};', start);
assert.ok(start > 0 && end > start, 'glyph dictionary not found');
const glyphs = new Map();
for (const m of source.slice(start, end).matchAll(/@"([^"]+)":@"([01]+)"/g)) glyphs.set(m[1], m[2]);
assert.equal(glyphs.size, 41, 'expected 26 letters, 10 digits and 5 punctuation glyphs');
for (const [ch, bits] of glyphs) { assert.equal(bits.length, 35, `${ch} must be 5x7`); assert.equal(ch.length, 1, `glyph key ${ch}`); }
const required = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-!.:?';
for (const ch of required) assert.ok(glyphs.has(ch), `missing glyph ${ch}`);
for (const word of ['FLAPPY BIRD', 'TAP OR SPACE', 'TO FLAP', 'GAME OVER', 'SCORE', 'BEST', 'NEW BEST!', 'A MEDAL', 'PLATINUM', 'GOLD', 'SILVER', 'BRONZE', 'TO PLAY AGAIN', 'PAUSE', 'PLAY', 'EXIT', 'SND', 'OFF', 'FLAP', 'RESET']) {
  for (const ch of word) if (ch !== ' ') assert.ok(glyphs.has(ch), `missing glyph for ${word}: ${ch}`);
}
// Every glyph must be unique and 1 bit per pixel; glyphs used by UI must differ from each other.
assert.equal(new Set(glyphs.values()).size, glyphs.size);
for (const bits of glyphs.values()) assert.match(bits, /^[01]{35}$/);
assert.equal(new Set(['A', 'B', 'C', 'M', '8', '0'].map(c => glyphs.get(c))).size, 6);
// The renderer keeps its own independent 5x7 font; verify its coverage too.
const render = fs.readFileSync(path.join(__dirname, '../Render.h'), 'utf8');
for (const ch of 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/!.-?') {
  if (ch === '\\') continue;
  assert.ok(render.includes(`case '${ch}': return "`), `Render.h missing glyph ${ch}`);
}
console.log(`PASS: ${glyphs.size} original 5x7 pixel glyphs, all 35 bits, complete captions and messages.`);
