# furniture_footprints.cpp (64 lines)

Source: `patches/Accessibility/furniture_footprints.cpp`

The floor that furniture stands on (furniture_footprints.h).

## Declarations (in source order)

- L14 `bool AtHeightOf(const Face& f, const Vector& p)`
- L19 `bool PieceInTheWay(int first, int end, const Vector& a, const Vector& b)`: The faces [first, end) are one piece.
- L31 `void Set(const Face* faces, int count)`
- L37 `bool Holds(const Face* faces, int count, const Vector& p)`
- L45 `void InTheWay(const Vector& a, const Vector& b, std::vector<acc::engine::WallEdge>& walls, std::vector<Face>& faces)`
