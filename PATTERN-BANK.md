# User pattern bank — JC303 MPC 1.1.1

Open **SEQUENCE → PATTERNS**. This bank saves sequences separately from sounds.
There are 16 user slots, shared by JC303 MPC instances on this device. No MIDI
controller is assigned by default.

## Save or recall with the same workflow

Only the active mode lights up; the other two remain dark.

1. Tap **STORE**, then tap the numbered destination slot. The current sequence
   replaces that slot. The mode returns to **RECALL** after a successful save.
2. Tap **RECALL**, then tap a numbered slot to load it. An empty slot keeps the
   current sequence. Tap RECALL at any time to cancel STORE or slot learning.
3. Wait until **STORAGE** says **Saved** before switching off the device.

The bank includes notes, all articulation flags, length, shuffle, gate/timing,
pitch settings and the key/scale highlights. It contains no synth or Drive settings.
The green slot marks the last pattern loaded or stored; edits are not saved
back automatically. Use STORE and the destination again to keep later edits.

The **RECALL SLOT** Q-Link still selects a slot directly, independently of touch
mode. **RECALL SELECTED** reloads that slot after edits. The older Store To and
Store Current parameters remain available for compatibility but are no longer
shown as the main touch workflow. Only the recall knob has a Q-Link.

A recall releases current notes, changes the sequence immediately and clears
its edit undo history. The synth, modulation and Drive controls stay unchanged.
Sequencer On/Off, recording and Host / Note Gate / Note Trigger are retained.
Note-driven patterns restart at step1 with their held/latched trigger retained;
host playback rejoins the MPC timeline on the next audio block. Changes are
not automatically delayed until the next bar.

## MIDI button for a specific pattern

1. Tap **LEARN SLOT**, then the slot to assign.
2. The selected slot gets an amber **MIDI LEARN** marker; the status identifies
   that pattern. Choosing another slot moves the marker. It disappears after
   learning, cancellation or loading a project/sound. Press a
   MIDI note/pad or a momentary CC button. This first press only assigns it.
3. Learning exits automatically. Release the button, then press it again to
   recall that exact pattern. All16 slots can have independent assignments.

Note On triggers the recall; Note Off and velocity-zero releases do not.
A held note fires once until released. CC buttons use a positive press pulse
(64–127), with zero for release; duplicate high pulses within150ms are ignored.
Learned trigger notes are consumed and do not play a synth note. Assigning a
control already used by another slot or Knob/Next/Previous moves its assignment.
**CLEAR MIDI** clears every bank assignment; it never erases stored patterns.
RECALL cancels unfinished slot learning without changing an assignment.

## Pattern changes in an MPC song

**RECALL SLOT** remains the automatable plugin parameter for choosing slots01–16.
Use the MPC's normal plugin automation controls to record or edit its values.
The STORE/RECALL touch mode and numbered touch buttons are deliberately excluded
from automation, so playing an automation lane cannot overwrite your bank.
A full MPC Arranger recording workflow has not been separately validated;
verify the recorded slot changes in your song.

Alternatively, place a learned slot-trigger note (or CC button press) in an MPC
sequence routed to this plugin. Each event recalls its assigned pattern when
it reaches the plugin. The event is a pattern command, not a sounding note.
MIDI offsets within an audio block are honored; there is no bar-quantized queue.
The same bank file is needed to reproduce a song on another device. Editing a
shared bank slot later also changes what that song will recall.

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

All three roles can be used together. The status line shows the selected slot’s direct assignment when present;
otherwise it lists KNOB, NEXT and PREV with their controller/note and channel. Assigning the same physical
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

Patterns and the learned assignments live in **pattern-bank.txt** in the installed
JC303 MPC folder. They survive sound/project changes and application/device
restarts. The OpenMPC installer preserves this file on updates. Existing 1.0.6 banks are
read without modification; an explicit save or learning action writes the new
version 2 bank format when only Knob/Next/Previous are used. Individual slot
assignments use version 3; existing version 1/2 banks load without being rewritten.
Version3 requires1.1.1 or newer. Back up the bank before downgrading; CLEAR MIDI
followed by Saved removes the new mappings and writes version 2 again. Back it up with
your user data; sound presets do not contain the whole bank.

Projects and sound presets still contain their current sequence as before.
Opening an older project does not automatically recall a bank slot or replace
its sequence. Copy the bank file as well if you need all slots on another device.

If STORAGE reports **Not saved**, keep the application running and back up your
work; the latest changes may exist only in memory. An invalid existing bank is
left untouched and storage is disabled instead of overwriting it.
