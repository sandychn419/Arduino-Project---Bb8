const test = require('node:test');
const assert = require('node:assert/strict');
const {createBrain} = require('../brain');
const {Dictation} = require('../dictation');
const {parseInstruction} = require('../pilot');

function speech(final, transcript) { return {isFinal: final, results: [{transcript}]}; }
function start(recorder) {
  const ticket = recorder.open();
  assert.ok(recorder.arm(ticket));
  recorder.started();
}
test('only the final, completed dictation can become a drive instruction', () => {
  const mic = new Dictation();
  start(mic);
  assert.equal(mic.result(speech(false, 'turn left')), 'turn left'); // draft for display
  assert.deepEqual(mic.end(), {final: ''});
  start(mic);
  mic.result(speech(false, 'turn left'));
  mic.result(speech(true, 'turn right for two seconds'));
  const cmd = parseInstruction(mic.end().final);
  assert.deepEqual([cmd.kind, cmd.t, cmd.s, cmd.ms], ['move', 0, 70, 2000]);
  assert.equal(mic.end(), null);
});
test('STOP or background cancels a recording even after a final event', () => {
  const mic = new Dictation();
  start(mic);
  mic.result(speech(true, 'roll forward'));
  assert.equal(mic.cancel(), true);
  assert.equal(mic.error('aborted'), false);
  assert.equal(mic.open(), null); // the old native recording is still closing
  assert.equal(mic.result(speech(true, 'turn right')), '');
  assert.equal(mic.end(), null);
  start(mic);
  assert.equal(mic.error(), true);
  assert.equal(mic.end(), null);
});
test('a late permission grant or result cannot start or submit a cancelled turn', () => {
  const mic = new Dictation();
  const old = mic.open();
  assert.equal(mic.cancel(), false);
  const next = mic.open();
  assert.equal(mic.arm(old), false);
  assert.equal(mic.error('aborted'), false);
  assert.equal(mic.result(speech(true, 'back up')), '');
  assert.equal(mic.end(), null);
  assert.equal(mic.arm(next), true);
});

const bytes = 270590880, magic = 'R0dVRg==';
function harness() {
  const files = new Map(), downloads = [], inits = [], completions = [];
  const data = {bytes, magic, status: 200, free: 500e6, stopped: 0};
  const FS = {
    documentDirectory: 'file:///phone/',
    getInfoAsync: async uri => ({exists: files.has(uri), size: files.get(uri)?.size}),
    readAsStringAsync: async (uri, opts) => {
      assert.deepEqual(opts, {position: 0, length: 4, encoding: 'base64'});
      return files.get(uri).header;
    },
    getFreeDiskStorageAsync: async () => data.free,
    moveAsync: async ({from, to}) => { assert.ok(files.has(from)); files.set(to, files.get(from)); files.delete(from); },
    deleteAsync: async uri => { files.delete(uri); },
    createDownloadResumable: (url, part, _, progress) => ({
      downloadAsync: async () => {
        downloads.push(url);
        files.set(part, {size: data.bytes, header: data.magic});
        progress({totalBytesWritten: data.bytes});
        return {status: data.status};
      },
    }),
  };
  data.respond = async () => ({text: ' Beep! Hello there. '});
  const init = async opts => {
    inits.push(opts); if (data.initError) throw Error('engine unavailable');
    await data.loadGate;
    return {
      completion: async params => { completions.push(params); return data.respond(); },
      stopCompletion: async () => { data.stopped++; },
    };
  };
  return {brain: createBrain(FS, init, 'ios'), FS, files, downloads, inits, completions, data};
}
test('model setup: one download, compatible cached install, no network on second launch', async () => {
  const {brain, files, downloads, FS} = harness();
  assert.equal(await brain.installed(), false);
  let percent;
  const job = brain.install(p => { percent = p; });
  assert.equal(brain.install(), job);
  await job;
  assert.ok(await brain.installed());
  assert.equal(percent, 99); // UI displays ready only after the atomic move
  assert.equal(files.size, 1);
  const restarted = createBrain(FS, null, 'ios');
  await restarted.install();
  assert.equal(downloads.length, 1);
  assert.match(downloads[0], /^https:\/\/huggingface\.co\/.+\/resolve\/[a-f0-9]{40}\//);
});
test('truncated, wrong-format and HTTP-error downloads never count as installed; retries work', async () => {
  for (const corrupt of [{bytes: 400}, {magic: 'AAAAAA=='}, {status: 403}]) {
    const {brain, files, data} = harness();
    Object.assign(data, corrupt);
    await assert.rejects(brain.install(), /Incomplete/);
    assert.equal(files.size, 0);
    assert.equal(await brain.installed(), false);
    Object.assign(data, {bytes, magic, status: 200});
    await brain.install(); assert.ok(await brain.installed());
  }
});
test('low disk: do not download and do not leave setup stuck', async () => {
  const {brain, downloads, data} = harness();
  data.free = 5e6;
  await assert.rejects(brain.install(), /Free at least/);
  assert.equal(downloads.length, 0);
  data.free = 500e6; await brain.install();
  assert.ok(await brain.installed());
});
test('offline inference reuses one engine, limits chat history and returns speakable text', async () => {
  const {brain, inits, completions} = harness();
  const history = Array.from({length: 8}, (_, i) => ({role: i % 2 ? 'assistant' : 'user', content: `${i}`}));
  assert.equal(await brain.answer(history, 'hello'), 'Beep! Hello there.');
  await brain.answer([], 'hello again');
  assert.equal(inits.length, 1);
  assert.match(inits[0].model, /^file:\/\/\/phone\/.+\.gguf$/);
  assert.equal(completions[0].messages[0].role, 'system');
  assert.deepEqual(completions[0].messages.slice(1).map(m => m.content), ['4', '5', '6', '7', 'hello']);
  assert.equal(completions[0].tools, undefined);
});
test('STOP during model loading prevents a pending completion from starting', async () => {
  const {brain, data, completions} = harness();
  let unlock; data.loadGate = new Promise(resolve => { unlock = resolve; });
  const reply = brain.answer([], 'hi'); brain.cancel(); unlock();
  assert.equal(await reply, ''); assert.equal(completions.length, 0);
});
test('STOP cancels active inference and suppresses late replies; model failures are retryable', async () => {
  const {brain, data} = harness();
  data.initError = true; await assert.rejects(brain.answer([], 'hi'), /unavailable/);
  data.initError = false;
  let started, finish;
  const running = new Promise(resolve => { started = resolve; });
  data.respond = () => new Promise(resolve => { finish = resolve; started(); });
  const reply = brain.answer([], 'hello'); await running;
  brain.cancel(); finish({text: 'old reply'});
  assert.equal(await reply, ''); assert.equal(data.stopped, 1);
  data.respond = async () => ({text: '  '});
  await assert.rejects(brain.answer([], 'hi again'), /No reply/);
});
