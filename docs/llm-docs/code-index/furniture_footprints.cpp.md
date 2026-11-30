# furniture_footprints.cpp (59 lines)

Source: `patches/Accessibility/furniture_footprints.cpp`

The floor that furniture stands on (furniture_footprints.h).

## Declarations (in source order)

- L14 `bool Holds(const Face& f, const Vector& p)`
- L19 `bool AtHeightOf(const Face& f, const Vector& p)`
- L24 `bool InTheWay(int first, int end, const Vector& a, const Vector& b)`: The faces [first, end) are one piece.
- L35 `void Set(const Face* faces, int count)`
- L41 `void AppendWalls(const Vector& a, const Vector& b, std::vector<acc::engine::WallEdge>& out)`
