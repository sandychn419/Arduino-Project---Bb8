import React, {useEffect, useRef, useState} from 'react';
import {AppState, Keyboard, KeyboardAvoidingView, PermissionsAndroid, Platform, Pressable,
  ScrollView, StyleSheet, Text, TextInput, View} from 'react-native';
import {SafeAreaProvider, SafeAreaView} from 'react-native-safe-area-context';
import Slider from '@react-native-community/slider';
import * as Speech from 'expo-speech';
import {ExpoSpeechRecognitionModule as Mic, useSpeechRecognitionEvent} from 'expo-speech-recognition';
import * as Brain from './brain';
import {Dictation} from './dictation';
import {Pilot, parseInstruction, requestArduino, examples} from './pilot';
import Sticks from './Sticks';

function Button({label, action, selected, disabled, danger}) {
  return <Pressable accessibilityRole="button" accessibilityState={{disabled: !!disabled}}
    disabled={disabled} onPress={danger ? undefined : action} onPressIn={danger ? action : undefined}
    style={({pressed}) => [s.btn, selected && s.selected, danger && s.stop, (pressed || disabled) && {opacity: .65}]}>
    <Text style={[s.buttonText, danger && {fontSize: 18}]}>{label}</Text>
  </Pressable>;
}

function Controller() {
  const [page, setPage] = useState('Drive'), [single, setSingle] = useState(false);
  const [speed, setSpeed] = useState(55), [link, setLink] = useState(false), [wheels, setWheels] = useState('—');
  const [text, setText] = useState(''), [messages, setMessages] = useState([]), [note, setNote] = useState('');
  const [ready, setReady] = useState(false), [progress, setProgress] = useState(null), [thinking, setThinking] = useState(false);
  const [voice, setVoice] = useState(false), [muted, setMuted] = useState(false);
  const pad = useRef(), scroll = useRef(), hist = useRef([]), busy = useRef(false), generation = useRef(0);
  const recorder = useRef(null), micTimer = useRef(), silent = useRef(false), chatVisible = useRef(false);
  if (!recorder.current) recorder.current = new Dictation();
  const mic = recorder.current;
  const pilotRef = useRef(null);
  if (!pilotRef.current) pilotRef.current = new Pilot({
    request: requestArduino,
    onReset: () => pad.current?.reset(),
    onLink: (ok, ack) => { setLink(ok); setWheels(ok ? `${ack.l}  /  ${ack.r}` : '—'); },
  });
  const pilot = pilotRef.current;
  function line(who, content) { setMessages(msg => [...msg.slice(-39), {who, content}]); }
  function cancelMic() {
    clearTimeout(micTimer.current);
    if (mic.cancel()) Mic.abort();
    setVoice(false);
  }
  function quiet() { generation.current++; Brain.cancel(); cancelMic(); void Speech.stop(); }
  function halt() { pilot.stop(); quiet(); setNote('STOP requested.'); }
  function navigate(target) {
    if (target === page) return;
    // A hidden manual stick must release. Switching back to Drive should
    // not cut off a spoken reply or restart a timed move.
    if (page === 'Drive') pilot.stop();
    cancelMic(); Keyboard.dismiss();
    chatVisible.current = target === 'Chat'; setPage(target); setNote('');
  }
  useEffect(() => {
    let alive = true;
    Brain.installed().then(ok => { if (alive) setReady(ok); }).catch(() => {});
    function activity(active) {
      pilot.setActive(active);
      if (!active) quiet();
    }
    activity(AppState.currentState !== 'background' && AppState.currentState !== 'inactive');
    const sub = AppState.addEventListener('change', state => activity(state === 'active'));
    const blur = Platform.OS === 'android' && AppState.addEventListener('blur', () => activity(false));
    const focus = Platform.OS === 'android' && AppState.addEventListener('focus', () => activity(AppState.currentState === 'active'));
    const timer = setInterval(() => { void pilot.tick(); }, 70);
    return () => { alive = false; clearInterval(timer); sub.remove(); blur?.remove?.(); focus?.remove?.(); activity(false); };
  }, [pilot]);

  function speak(content, id = generation.current) {
    if (silent.current || mic.turn || !pilot.active || id !== generation.current) return;
    Speech.speak(content, {language: 'en-US', pitch: 1.15, rate: .98, useApplicationAudioSession: false,
      onError: () => setNote('No speech output. Check your media volume, selected speaker, and installed English voice.')});
  }
  function bb8(content) { line('BB-8', content); speak(content); }
  async function send(input) {
    const q = input.trim().slice(0, 360);
    if (!q || !pilot.active || !chatVisible.current) return;
    const cmd = parseInstruction(q);
    if (cmd.kind === 'chat' && busy.current) { setNote('Finishing my last answer. Tap Send to retry in a moment.'); setText(q); return; }
    setText(''); setNote(''); line('You', q);
    if (cmd.kind === 'stop') { halt(); bb8(link ? 'Stop requested.' : 'No drive link.'); return; }
    if (cmd.kind === 'move') {
      const sent = pilot.move(cmd);
      bb8(sent ? `Command: ${cmd.direction} for ${cmd.ms / 1000} ${cmd.ms === 1000 ? 'second' : 'seconds'}.` : 'No drive link. Join BB8-Drive, then give me a new instruction.');
      return;
    }
    if (cmd.kind === 'unsupported') { bb8(examples); return; }
    if (!ready) { setNote('Download the chat model on internet Wi-Fi first. Drive instructions already work.'); return; }
    busy.current = true; setThinking(true);
    const id = generation.current;
    try {
      const reply = await Brain.answer(hist.current, q);
      if (id !== generation.current || !reply) return;
      hist.current = [...hist.current.slice(-2), {role: 'user', content: q}, {role: 'assistant', content: reply}];
      bb8(reply); // Text-to-speech only. Never feed an AI reply to parseInstruction().
    } catch (e) { if (id === generation.current) setNote(`Chat unavailable: ${e.message}`); }
    finally { busy.current = false; setThinking(false); }
  }
  async function download() {
    setProgress(0); setNote('');
    try { await Brain.install(setProgress); setReady(true); setNote('AI installed. You can now join BB8-Drive.'); }
    catch (e) { setNote(`Download failed. Use internet Wi-Fi, then retry. ${e.message}`); }
    finally { setProgress(null); }
  }

  async function listen() {
    if (mic.turn) {
      if (mic.turn.phase === 'listening') Mic.stop();
      return;
    }
    const turn = mic.open();
    setVoice(true); setNote('');
    try {
      await Speech.stop();
      if (mic.turn !== turn) return;
      const permission = await Mic.requestPermissionsAsync();
      if (mic.turn !== turn || !pilot.active) {
        // The system permission sheet may have interrupted the first tap.
        if (chatVisible.current && !mic.turn) setNote(permission.granted ? 'Permission granted. Tap Speak to begin.' : 'Enable microphone and speech permissions in Settings, or type instead.');
        return;
      }
      if (!permission.granted) throw Error('Enable microphone and speech permissions in phone Settings, or type instead.');
      if (!Mic.isRecognitionAvailable() || !Mic.supportsOnDeviceRecognition()) throw Error('On-device English dictation is unavailable on this phone. You can still type.');
      if (!mic.arm(turn)) return;
      Mic.start({lang: 'en-US', requiresOnDeviceRecognition: true, interimResults: true,
        continuous: false, recordingOptions: {persist: false}});
      micTimer.current = setTimeout(() => { if (mic.turn === turn) Mic.stop(); }, 12000);
    } catch (e) {
      if (mic.turn === turn) { mic.error(); setVoice(false); setNote(e.message); }
    }
  }
  useSpeechRecognitionEvent('start', () => mic.started());
  useSpeechRecognitionEvent('result', e => {
    const heard = mic.result(e);
    if (heard) setText(heard);
  });
  useSpeechRecognitionEvent('error', e => {
    const report = mic.error(e.error);
    if (mic.turn?.phase === 'permission') return;
    clearTimeout(micTimer.current); setVoice(false);
    if (report) setNote(`Nothing sent (${e.error}). Check the offline English speech pack, retry, or type.`);
  });
  useSpeechRecognitionEvent('end', () => {
    const turn = mic.end();
    if (mic.turn) return;
    clearTimeout(micTimer.current); setVoice(false);
    if (turn?.final) void send(turn.final);
    else if (turn) setNote('No final transcript. Nothing sent; you can edit the text and tap Send.');
  });
  async function speechPack() {
    try {
      const result = await Mic.androidTriggerOfflineModelDownload({locale: 'en-US'});
      setNote(`English speech pack: ${result.status}.`);
    } catch (e) { setNote(`Check your phone’s offline English speech settings. ${e.message}`); }
  }
  async function allowNetwork() {
    try {
      const result = await PermissionsAndroid.request('android.permission.ACCESS_LOCAL_NETWORK');
      setNote(result === 'granted' ? 'Local network enabled.' : 'Enable Nearby devices / Local network in phone Settings.');
    } catch { setNote('Enable Local network for Pocket Pilot in phone Settings.'); }
  }

  return <SafeAreaView style={s.screen}>
    <KeyboardAvoidingView style={s.screen} behavior={Platform.OS === 'ios' ? 'padding' : undefined}>
      <View style={s.top}>
        <Text style={s.title}>BB-8 <Text style={s.orange}>PILOT</Text></Text>
        <Text style={{color: link ? '#70dfa4' : '#f6bc79'}}>{link ? '●  Drive linked' : '○  No drive link'}</Text>
        <Button label="STOP" danger action={halt}/>
      </View>
      <View style={s.row}>
        {['Drive', 'Chat'].map(p => <Button key={p} label={p} selected={p === page} action={() => navigate(p)}/>)}
        <Button label={muted ? 'Unmute' : 'Mute'} action={() => {
          silent.current = !silent.current; setMuted(silent.current); if (silent.current) void Speech.stop();
        }}/>
      </View>
      {page === 'Drive' ? <>
        <View style={s.row}>
          <Button label={single ? '1 stick' : '2 sticks'} action={() => { pilot.stop(); setSingle(!single); }}/>
          <Text style={s.light}>Speed {speed}%</Text>
          <Slider accessibilityLabel="Speed limit" style={{flex: 1, height: 40}} minimumValue={20} maximumValue={100}
            step={5} value={speed} minimumTrackTintColor="#f59a38" onValueChange={v => {pilot.speed = v; setSpeed(v);}}/>
        </View>
        <Sticks ref={pad} single={single} pilot={pilot}/>
        <Text style={s.hint}>{link ? `Motor PWM · left / right: ${wheels}` : 'Join BB8-Drive Wi-Fi. Keep the connection even though it has no internet.'}</Text>
        {!link && Platform.OS === 'android' && Number(Platform.Version) >= 37 &&
          <Button label="Allow local network" action={allowNetwork}/>}
      </> : <>
        {!ready && <Button disabled={progress !== null} label={progress === null ? 'Download offline AI · 271 MB' : `Downloading AI · ${progress}%`} action={download}/>}
        <ScrollView ref={scroll} style={s.log} keyboardShouldPersistTaps="handled" onContentSizeChange={() => scroll.current?.scrollToEnd()}>
          <Text style={s.hint}>{ready ? 'Local AI ready.' : 'Use internet Wi-Fi once for AI setup.'} {examples}</Text>
          <Text style={s.hint}>Voice plays through your phone’s selected audio output. Speak sends your final transcript when you pause or tap Finish.</Text>
          <Button label="Test speaker" disabled={voice || muted} action={() => speak('BB-8 here. My voice is online.')}/>
          {Platform.OS === 'android' && <Button label="Set up offline English dictation" action={speechPack}/>}
          {messages.map((m, i) => <View key={i} style={[s.bubble, m.who === 'You' && s.userBubble]}>
            <Text style={s.speaker}>{m.who}</Text><Text selectable style={s.light}>{m.content}</Text>
          </View>)}
          {thinking && <Text style={s.hint}>BB-8 is thinking on this phone…</Text>}
        </ScrollView>
        <View style={s.row}>
          <Button label={voice ? 'Finish' : 'Speak'} selected={voice} action={listen}/>
          <TextInput accessibilityLabel="Message to BB-8" style={s.input} value={text} onChangeText={setText} maxLength={360}
            editable={!voice} placeholder={voice ? 'Listening…' : 'Message BB-8…'} placeholderTextColor="#a1b0bf"
            returnKeyType="send" onSubmitEditing={() => { if (!voice) void send(text); }}/>
          <Button label="Send" disabled={voice || !text.trim()} action={() => send(text)}/>
        </View>
      </>}
      {!!note && <Text accessibilityLiveRegion="polite" style={s.notice}>{note}</Text>}
    </KeyboardAvoidingView>
  </SafeAreaView>;
}

export default function App() { return <SafeAreaProvider><Controller/></SafeAreaProvider>; }
const s = StyleSheet.create({
  screen: {flex: 1, backgroundColor: '#111820', paddingHorizontal: 5},
  top: {flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between', paddingVertical: 5, gap: 5},
  title: {fontSize: 21, fontWeight: '900', color: '#f5f2ee'}, orange: {color: '#ffa544'},
  row: {flexDirection: 'row', alignItems: 'center', gap: 8, paddingVertical: 4},
  btn: {backgroundColor: '#273642', borderRadius: 12, paddingVertical: 9, paddingHorizontal: 13, alignItems: 'center'},
  selected: {backgroundColor: '#87501b'}, stop: {backgroundColor: '#ba3137', minWidth: 78},
  buttonText: {fontWeight: '800', color: 'white'}, light: {color: '#f4f4f2', fontSize: 15},
  hint: {color: '#b7c8d6', padding: 8, fontSize: 14}, notice: {color: '#ffcb89', padding: 5},
  log: {flex: 1, marginVertical: 4, backgroundColor: '#18212b', borderRadius: 14},
  bubble: {backgroundColor: '#443420', margin: 5, padding: 9, maxWidth: '90%', alignSelf: 'flex-start', borderRadius: 10},
  userBubble: {backgroundColor: '#254764', alignSelf: 'flex-end'}, speaker: {color: '#f3bb73', fontSize: 12, fontWeight: '700'},
  input: {flex: 1, minWidth: 30, borderWidth: 1, borderColor: '#687a8b', borderRadius: 10, padding: 8, color: 'white', fontSize: 16},
});
