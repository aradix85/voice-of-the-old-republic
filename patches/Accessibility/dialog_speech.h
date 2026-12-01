// Dialog narration, polled each tick: the NPC line (silenced where the
// speaker's voice-over already says it, unless the HumanSubtitles toggle is
// on), a computer terminal's output, the security-camera feed's hint, and
// bark bubbles. The replies are read through the listbox specs
// (menus_listbox.cpp).

#pragma once

namespace acc::dialog_speech {

// Idle when no dialog panel is mounted.
void Tick();

// The text of the entry the engine is about to show, as the conversation
// file has it: the tokens unfilled and the writers' notes in braces still in.
// From the hook in CGuiInGame::HandleDialogEntry (KOTOR 2). An entry that is
// nothing but notes is a moment of the scene without a line, and the notes
// say what happens in it: they are spoken once the panel shows that moment,
// with no line and no reply.
void NoteEntryText(const char* raw);

// True when someone else speaks the open conversation's line. False for a
// message nobody speaks: a script's notice, such as the one at the rim of a
// desert, also when the script has the player hold it with herself (the ramp
// of the shuttle in KOTOR 2's 232tel).
bool ConversationHasSpeaker();

}  // namespace acc::dialog_speech
