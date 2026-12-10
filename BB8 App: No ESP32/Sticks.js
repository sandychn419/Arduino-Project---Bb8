import React, {forwardRef, useImperativeHandle, useRef, useState} from 'react';
import {Text, View} from 'react-native';
import {stickTouches} from './pilot';

// One touch surface tracks both finger IDs; React Native's single gesture
// responder would otherwise let one stick steal the other stick's finger.
export default forwardRef(function Sticks({single, pilot}, ref) {
  const [box, setBox] = useState({width: 0, height: 0});
  const fingers = useRef(new Map());
  const [knobs, draw] = useState([[0, 0], [0, 0]]);
  function reset() { fingers.current.clear(); draw([[0, 0], [0, 0]]); }
  useImperativeHandle(ref, () => ({reset}));
  const {width: w, height: h} = box;
  const size = Math.max(0, Math.min(210, h - 27, single ? w * .72 : w * .44));
  const r = size / 2, cy = (h - 22) / 2;
  const cx = side => w * (single ? .5 : side === 0 ? .25 : .75);

  function touch(event, phase) {
    const xy = stickTouches(fingers.current, event.nativeEvent.changedTouches, phase, {single, w, cx, cy, r}, pilot);
    if (xy) draw(xy);
  }
  return <View style={{flex: 1, minHeight: 75}} onLayout={e => {
    const {width, height} = e.nativeEvent.layout;
    if (fingers.current.size) pilot.stop();
    setBox({width, height});
  }} onTouchStart={e => touch(e, 'start')} onTouchMove={e => touch(e, 'move')}
    onTouchEnd={e => touch(e, 'end')} onTouchCancel={e => touch(e, 'cancel')}>
    {(single ? [0] : [0, 1]).map(i => <View key={i} pointerEvents="none" style={{
      position: 'absolute', top: cy - r, left: cx(i) - r, width: size, height: size,
      backgroundColor: '#1b2630', borderColor: '#435568', borderWidth: 3, borderRadius: r, alignItems: 'center', justifyContent: 'center',
    }}>
      <View style={{position: 'absolute', width: single || i ? '80%' : 4, height: single || i ? 4 : '80%', backgroundColor: '#405364'}}/>
      {single && <View style={{position: 'absolute', width: 4, height: '80%', backgroundColor: '#405364'}}/>}
      <View style={{width: size * .35, height: size * .35, borderRadius: r, backgroundColor: '#f5efe5', borderWidth: 4, borderColor: '#f59a38',
        transform: [{translateX: knobs[i][0] * r * .62}, {translateY: knobs[i][1] * r * .62}]}}/>
      <Text style={{position: 'absolute', bottom: -24, color: '#b8c5d1', fontWeight: '700'}}>{single ? 'DRIVE' : i ? 'TURN' : 'THROTTLE'}</Text>
    </View>)}
  </View>;
});
