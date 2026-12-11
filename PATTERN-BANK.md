# User pattern bank — JC303 MPC 1.1.0

Open **SEQUENCE → PATTERNS**. This bank saves sequences separately from sounds.
There are 16 user slots, shared by JC303 MPC instances on this device. No MIDI
controller is assigned by default.

## Save a pattern

1. Edit or generate your sequence as usual, including its length (up to 64 steps).
2. In PATTERNS, turn **STORE TO** to the destination slot. This does not load it.
3. Tap **STORE CURRENT**. This replaces that slot's previous pattern.
4. Wait until **STORAGE** says **Saved** before switching off the device.

The bank includes notes, all articulation flags, length, shuffle, gate/timing,
pitch settings and the key/scale highlights. It contains no synth or Drive settings.
The green slot marks the last pattern loaded or stored; subsequent edits are not
automatically written back. Use STORE CURRENT again when you want to keep edits.

## Recall with touch or Q-Links

Tap a numbered slot, or turn **RECALL SLOT** with its Q-Link. **RECALL SELECTED**
reloads that slot even if you have edited the current pattern since loading it.
An empty slot leaves the current sequence intact. STORE TO has its own Q-Link;
buttons and MIDI LEARN are operated by touch.

A recall releases current notes, changes the sequence immediately and clears
its edit undo history.
The synth, modulation and Drive controls stay unchanged. Sequencer On/Off,
recording and Host / Note Gate / Note Trigger selection are retained. Note-driven
patterns restart at step 1 with the held/latched trigger retained; host playback
rejoins the MPC timeline on the next audio block. There is no bar-quantized queue.

## Optional MIDI Learn

There are three independent illuminated buttons. A lit **LISTENING...** button
is waiting for input; it turns off after learning. Tap it again to cancel.
There are no predefined MIDI assignments.

- **LEARN KNOB:** move an absolute MIDI knob. Its 0–127 range selects all 16
  slots: 0–7 selects 01, 8–15 selects 02, through 120–127 for 16.
- **LEARN NEXT:** press a MIDI button. Subsequent presses select the next stored
  pattern, skipping empty slots and wrapping from the end back to the start.
- **LEARN PREV:** assign another button to select the previous stored pattern,
  also skipping empty slots and wrapping.

The first message assigns the control without changing the pattern. Button
learning supports CC buttons (a positive press pulse, normally 127, and an
optional zero release) and MIDI Note On/Off buttons or pads. Releases do not
advance. Learned note buttons are consumed, so they do not play or record a
synth note. A held note button only advances once until released; duplicate CC
press pulses within 150 ms are ignored. Use momentary/pulse CC button mode.

All three roles can be used together. The status line lists KNOB, NEXT and PREV
with their learned controller/note and MIDI channel. Assigning the same physical
control to a different role moves its assignment. **CLEAR MIDI** removes all
three; touch and Q-Links remain available.

Repeated knob values within one slot do not reload it or discard live edits.
Loading a sound/project cancels unfinished learning. Sustain, All Notes Off/panic
and RPN/NRPN controls are excluded from learning. Relative encoder messages do
not represent a full knob position. Existing plugin MIDI controls remain
available; a learned bank assignment takes priority for that control/channel.

One-shot interface buttons (Store, Copy, Undo and other actions) reset themselves
after each tap, including while playback is stopped; no extra OFF tap is needed.

## Persistence and backup

Patterns and the three learned assignments live in **pattern-bank.txt** in the installed
JC303 MPC folder. They survive sound/project changes and application/device
restarts. The OpenMPC installer preserves this file on updates. Existing 1.0.6 banks are
read without modification; an explicit save or learning action writes the new
version 2 bank format, retaining their patterns. Back it up with
your user data; sound presets do not contain the whole bank.

Projects and sound presets still contain their current sequence as before.
Opening an older project does not automatically recall a bank slot or replace
its sequence. Copy the bank file as well if you need all slots on another device.

If STORAGE reports **Not saved**, keep the application running and back up your
work; the latest changes may exist only in memory. An invalid existing bank is
left untouched and storage is disabled instead of overwriting it.
