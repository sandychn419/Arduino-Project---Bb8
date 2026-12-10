// SmolLM2-360M-Instruct, Apache 2.0. Pin the exact GGUF revision so an
// upstream replacement cannot invalidate the installed-model size check.
const name = 'SmolLM2-360M-Instruct-Q4_K_M.gguf';
const url = `https://huggingface.co/bartowski/SmolLM2-360M-Instruct-GGUF/resolve/7be6f65f1db715fe5dc5a4634c0d459b4eed42ec/${name}`;
const size = 270590880;
function createBrain(FS, initLlama, os) {
  const path = FS.documentDirectory + name;
  const part = path + '.part';
  let download, engine, generating, session = 0;
  async function valid(uri) {
    const file = await FS.getInfoAsync(uri);
    if (!file.exists || file.size !== size) return false;
    // Read four header bytes, not a 271 MB JS string. "GGUF" in base64.
    return (await FS.readAsStringAsync(uri, {encoding: 'base64', position: 0, length: 4})) === 'R0dVRg==';
  }
  function install(onProgress = () => {}) {
    if (!download) download = (async () => {
      if (await valid(path)) return;
      // These two locations belong exclusively to this app's model download.
      // A killed download must not consume the free space needed for a retry.
      await FS.deleteAsync(part, {idempotent: true});
      await FS.deleteAsync(path, {idempotent: true});
      if ((await FS.getFreeDiskStorageAsync()) < size + 30e6) throw Error('Free at least 310 MB on your phone first.');
      try {
        const task = FS.createDownloadResumable(url, part, {}, ({totalBytesWritten}) => {
          onProgress(Math.min(99, Math.floor(100 * totalBytesWritten / size)));
        });
        const response = await task.downloadAsync();
        if (response?.status !== 200 || !await valid(part)) throw Error('Incomplete or invalid model file.');
        await FS.moveAsync({from: part, to: path});
      } finally { await FS.deleteAsync(part, {idempotent: true}); }
    })().finally(() => { download = null; });
    return download;
  }
  async function answer(history, userText) {
    const id = session;
    if (!engine) engine = Promise.resolve().then(() => initLlama({
      model: path, n_ctx: 2048, n_batch: 128, n_threads: 2,
      n_gpu_layers: os === 'ios' ? 99 : 0, use_mlock: false,
    })).catch(error => { engine = null; throw error; });
    const context = await engine;
    if (id !== session) return '';
    const messages = [
      {role: 'system', content: 'You are BB-8, a friendly rolling droid. Answer in one or two short sentences for speech. You have no eyes or sensors. You only chat; the separate drive controls move the robot. Never claim to have performed a maneuver.'},
      ...history.slice(-4).map(({role, content}) => ({role, content: content.slice(0, 360)})),
      {role: 'user', content: userText.slice(0, 360)},
    ];
    generating = context;
    try {
      const {text} = await context.completion({
        messages, n_predict: 72, temperature: .65, stop: ['<|im_end|>', '<|im_start|>', '<|endoftext|>'],
      });
      if (id !== session) return '';
      if (!text?.trim()) throw Error('No reply this time. Try a shorter question.');
      return text.trim();
    } finally { generating = null; }
  }
  function cancel() {
    ++session;
    if (generating) void generating.stopCompletion().catch(() => {});
  }
  return {installed: () => valid(path), install, answer, cancel};
}

let native;
function current() {
  return native ??= createBrain(require('expo-file-system/legacy'),
    // Loading the native inference library isn't necessary to drive or dictate.
    opts => require('llama.rn').initLlama(opts), require('react-native').Platform.OS);
}
module.exports = {
  createBrain, installed: () => current().installed(), install: cb => current().install(cb),
  answer: (history, text) => current().answer(history, text), cancel: () => native?.cancel(),
};
