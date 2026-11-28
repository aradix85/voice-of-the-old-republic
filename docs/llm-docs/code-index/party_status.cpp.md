# party_status.cpp (273 lines)

Source: `patches/Accessibility/party_status.cpp`

Party status — see party_status.h.

## Declarations (in source order)

- L67 `std::vector<Member> PartyMembers()`
- L80 `std::string NameOf(void* obj)`
- L86 `bool ReadSecurityK2(void* creature, int& out)`
- L100 `bool ReadSecurity(void* creature, int& out)`
- L124 `bool InWorldAndFree()`
- L132 `std::string MembersBehind(float beyondM, float* outLeftM)`
- L151 `std::string HealthLine(bool forKey)`
- L193 `bool AnyoneDown()`
- L200 `void PollHotkey()`
- L209 `void TickHealthWarnings(bool inCombat)`
- L232 `void Tick()`
- L254 `bool SecurityOf(void* serverCreature, int& outScore)`
- L258 `bool BestSecurity(std::string& outName, int& outScore)`
