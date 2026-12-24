// Host self-test: node tools/test_ofl_import.js
const assert = require('node:assert');
const src = require('node:fs').readFileSync(__dirname + '/../include/web_ui.h', 'utf8');
const block = src.split('// OFL-CONVERT-BEGIN')[1]?.split('// OFL-CONVERT-END')[0];
assert(block, 'converter block missing in web_ui.h');
const oflModes = new Function(block + 'return oflModes;')();

const color = c => ({capability: {type: 'ColorIntensity', color: c}});
const dim = {capability: {type: 'Intensity'}};
const one = (availableChannels, channels, extra) =>
  oflModes({availableChannels, modes: [{name: 'm', channels}], ...extra})[0].channels;

assert.deepStrictEqual(
  one({'R LED': color('Red'), G: color('Green'), 'Blue 1': color('Blue'), W: color('White'),
       WW: color('Warm White'), CW: color('Cold White'), Amber: color('Amber')},
      ['R LED', 'G', 'Blue 1', 'W', 'WW', 'CW', 'Amber']),
  ['Red', 'Green', 'Blue', 'White', 'White', 'White', 'Amber']);
assert.deepStrictEqual(
  one({'Master Dimmer': dim, intensity: dim, Dimmer: dim, 'Strobe Intensity': dim,
       Pan: {capability: {type: 'Pan'}, fineChannelAliases: ['Pan fine']},
       Wheel: {capabilities: [{type: 'ColorIntensity', color: 'Red'}, {type: 'NoFunction'}]}},
      ['Master Dimmer', 'intensity', 'Dimmer', 'Strobe Intensity', 'Pan', 'Pan fine', 'Wheel', null, 'Speed / Macro']),
  ['Dimmer', 'Dimmer', 'Dimmer', 'Strobe Intensity', 'Pan', 'Pan fine', 'Wheel', 'Unused', 'Speed / Macro']);

// pixel modes
const tmpl = {'Red $pixelKey': color('Red'), 'Green $pixelKey': color('Green')};
const insert = (repeatFor, channelOrder) =>
  ({insert: 'matrixChannels', repeatFor, channelOrder, templateChannels: ['Red $pixelKey', 'Green $pixelKey']});
const pixels = (channels, matrix) => one({Dimmer: dim}, channels, {templateChannels: tmpl, matrix});
assert.deepStrictEqual(pixels(['Dimmer', insert(['1', '2', '3', '4'], 'perPixel')], {}),
  ['Dimmer', 'Red', 'Green', 'Red', 'Green', 'Red', 'Green', 'Red', 'Green']);
assert.deepStrictEqual(pixels([insert('eachPixelXYZ', 'perChannel')], {pixelCount: [2, 2, 1]}),
  ['Red', 'Red', 'Red', 'Red', 'Green', 'Green', 'Green', 'Green']);
assert.deepStrictEqual(pixels([insert('eachPixelABC', 'perPixel')], {pixelKeys: [[['a', null, 'b']]]}),
  ['Red', 'Green', 'Red', 'Green']);
assert.deepStrictEqual(pixels([insert('eachPixelGroup', 'perPixel')], {pixelGroups: {L: [], R: []}}),
  ['Red', 'Green', 'Red', 'Green']);
// resolved template keys listed directly; a fine byte must not become a colour
assert.deepStrictEqual(pixels(['Red 1', 'Green Left', 'Red 1 fine'], {pixelKeys: [[['1', 'Left']]]}),
  ['Red', 'Green', 'Red 1 fine']);
// only real pixel keys fill a template (GigBAR 2 has "White / UV Strobe Speed")
assert.deepStrictEqual(pixels(['Red 1 / Running Speed', 'Red 9'], {pixelCount: [4, 1, 1]}),
  ['Red 1 / Running Speed', 'Red 9']);
assert.deepStrictEqual(pixels(['Red 2', 'Green (2, 1)'], {pixelCount: [2, 2, 1]}), ['Red 2', 'Green']);
assert.deepStrictEqual(pixels(['Red Bar'], {pixelGroups: {Bar: []}}), ['Red']);
for (const order of ['perPixel', 'perChannel']) {
  assert.strictEqual(pixels([insert('eachPixelXYZ', order)], {pixelCount: [100, 100, 1]}).length, 33);
}
assert.strictEqual(oflModes({availableChannels: {}, modes: [{name: 'big', channels: Array(40).fill('x')}]})[0].channels.length, 33);

// a template that also strobes is not a plain colour: keep the full key
assert.deepStrictEqual(one({}, ['Red Laser'], {matrix: {pixelKeys: [[['Laser']]]},
  templateChannels: {'Red $pixelKey': {capabilities: [{type: 'ColorIntensity', color: 'Red'}, {type: 'ShutterStrobe'}]}}}),
  ['Red Laser']);
const mode = channels => ({modes: [{name: 'x', channels}]});
for (const bad of [null, {}, [], {modes: []}, {modes: [{name: 'x'}]}, {modes: {}},
                   mode([{name: 'Red'}]), mode([5]), mode([insert('eachPixelXYZ', 'perPixel')])]) {
  assert.throws(() => oflModes(bad), /fixture/i, JSON.stringify(bad));
}
console.log('ofl_import: OK');
