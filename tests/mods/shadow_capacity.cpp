// Compile the stock and corrected fill prefixes against the same tiny mesh.
#include <cassert>
#include <cstddef>
#include <limits>

struct GEPhysicalModel {};
struct GETransformation { explicit GETransformation(bool) {} };
struct Position {
    float mX, mY, mZ;
    float GetX() const { return mX; }
    float GetY() const { return mY; }
    bool operator==(Position p) const { return mX == p.mX && mY == p.mY && mZ == p.mZ; }
};
struct Shadow { Position mLocation; };
struct Type { float mScale; long mTileSize; };
struct Unit { Type* mUnitClass; long id; long GetUnitID() { return id; } };
struct Memory { Unit* mUnit; };
struct Mesh { float GetMeshZ(float x, float y) { return x - y; } };
struct EEMap { Mesh mTerrainMesh; };
struct World { EEMap* mMap; } gWorld;

static void stock(Memory* inDoppelganger, Shadow* outObject, long inX, long inY)
{
#include "stock.inc"
}

static void current(Memory* inDoppelganger, Shadow* outObject, long inX, long inY,
                    unsigned long ioCount, unsigned long inMaximum)
{
#include "current.inc"
}

int main()
{
    EEMap map;
    gWorld.mMap = &map;
    Type type{1.0f, 2};
    Unit unit{&type, 0};
    Memory memory{&unit};
    Shadow slots[2]{};
    for (long i = 0; i < 27; ++i) {
        unit.id = i;
        Shadow reference{};
        stock(&memory, &reference, i, -i);
        current(&memory, slots + 1, i, -i, 1, 2);
        assert(slots[1].mLocation == reference.mLocation);
    }
    // Use a valid sentinel for the old writes. The corrected prefix can
    // receive the real one-past pointer or no storage at all.
    Position sentinel{77, 88, 99};
    Shadow spare{sentinel};
    stock(&memory, &spare, 1, 2);
    assert(!(spare.mLocation == sentinel));
    spare.mLocation = sentinel;
    current(&memory, &spare, 1, 2, 2, 2);
    assert(spare.mLocation == sentinel);
    current(&memory, slots + 2, 1, 2, 2, 2);
    current(nullptr, nullptr, 0, 0, 0, 0);
    current(nullptr, nullptr, 0, 0, std::numeric_limits<unsigned long>::max(), 2);
}
