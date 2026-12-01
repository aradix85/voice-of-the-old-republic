// Engine-free text comparisons, for matching engine-rendered text against
// our own TLK resolution of the same strref.

#pragma once

#include <cstddef>
#include <string>

namespace acc::text {

// Case-sensitive compare that ignores leading/trailing whitespace on both
// sides. The compare to reach for whenever engine-RENDERED text is matched
// against our own LookupTlk resolution of the same strref: the two are not
// byte-identical, because the engine pads captions when it builds the
// gui_string. KOTOR 2 renders every close button as " Close" against a
// TLK that says "Close", which is exactly how a plain strcmp let the
// close-button chain filter fail on every K2 sub-screen. (The 0x11 glyph
// marker that K2 puts ahead of that pad space is NOT whitespace and is not
// this function's job — ReadGuiString removes it at the read.)
bool EqualsTrimmed(const char* a, const char* b);

// EqualsTrimmed for lines the engine token-substitutes at render time
// (<FullName> and friends): the stored text's literal segments must appear
// left to right in the rendered line, a token matches any run of characters,
// and padding spaces at either end do not count. Without a token it is
// EqualsTrimmed.
bool MatchesWithTokens(const char* rendered, const char* stored);

// A copy without the notes in braces that KOTOR 2's writers and level
// designers left in the text: an acting direction in a dialogue line
// ("{Equip weapon}Select...") or a note in an object name
// ("Footlocker{Spikes}"). Each run of spaces is left as one, none at either
// end. A brace that is never closed stays.
std::string WithoutBraces(const char* s);

// The notes in braces of a text that says nothing else, without their braces
// and joined by ". ": what the writers put down for a moment of a scene that
// has no line ("{Bao-Dur repulsor strikes the shield}"). Empty when the text
// has words of its own, where a note is a direction for the voice actor, and
// when it has no note.
std::string NotesOfWordlessText(const char* s);

// MatchesWithTokens for a dialogue line against its TLK text. KOTOR 2's TLK
// opens or splits thousands of lines with an acting direction in braces
// ("{Equip weapon}") that the engine does not show; those are left out of
// both sides, and runs of spaces count as one, so the match holds whether the
// line arrives with or without them.
bool MatchesDialogLine(const char* rendered, const char* stored);

// True when `needle` occurs in `haystack`, ASCII letter case ignored. An
// empty or null needle matches nothing.
bool ContainsIgnoreCase(const char* haystack, const char* needle);

// True when both names end in the same word of at least `minLen` characters,
// ASCII letter case ignored: "Ancient Computer" and "Rakata Computer".
bool SameLastWord(const char* a, const char* b, size_t minLen);

// How a map note's name stands to the name of something near it.
enum class NoteNames {
    Nothing,  // the names have nothing to do with each other
    Alike,    // the thing's name holds the note's, or both end in one word
              // of at least `minLen` characters ("Computer" at the Rakata
              // Computer)
    Whole,    // the note holds the thing's whole name: "Garage, Workbench"
              // names the Workbench, "Freyyr" names Freyyr
};
NoteNames NoteNamesThing(const char* note, const char* thing, size_t minLen);

}  // namespace acc::text
