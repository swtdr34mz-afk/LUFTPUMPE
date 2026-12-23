/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "PUMP", u8"How deep it ducks." },
    { "RATE", u8"How often: 1/4 is every beat." },
    { "SMOOTH", u8"Rounds the curve: softer, no edges." },
    { "SWING", u8"Every second pump a little later." },
    { "PHASE", u8"Moves the curve earlier or later." },
    { "LOW ONLY", u8"Only what is below this pumps, the rest stays. OFF: everything pumps." },
    { "TRIGGER", u8"SONG: in time with the song. MIDI: every note starts the curve." },
    { "MIX", u8"Dry to wet." },
    { "DISPLAY", u8"The curve: sixteen points on a smooth line. Drag them up and down." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"The pump of a sidechain without a sidechain.", u8"" },
    { 'H', u8"Pumping in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on a pad or a bass (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Press play and turn PUMP." },
    { 'R', u8"STEP 3", u8"Drag the points on the display until it breathes with your kick." },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"For a kick that is not on every beat: set TRIGGER to MIDI (PRO) and send the notes of the kick to it.", u8"" },
    { 'P', u8"With the song stopped you can still play through it live: it begins with your first sound and rests after a bar of silence.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
