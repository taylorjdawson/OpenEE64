// terrain_regression.py extracts the production definitions and supplies them below.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

constexpr int kStageOpModulate = 1;
constexpr int kWaterInfoShorelineMask = 0x1e;
bool gAoCTerrainAsEmpireEarth = false;
bool UIsNone32(unsigned long id) { return static_cast<uint32_t>(id) == UINT32_MAX; }

struct GETextureDescription {
    int mPixelDepth, mNumMipLevelsToDrop, mSurfaceVolatility, mFrameFormat;
    bool mIs3DRenderable, mIsTransparencyEnabled, mHasAlpha, mCreateMIPMaps;
};
struct GETexture {
    int refs = 0, alpha = 0, color = 0;
    void Reference() { ++refs; }
    void Dereference() { assert(refs == 1); --refs; }
    void SetStageAlphaMode(int mode, int) { alpha = mode; }
    void SetStageColorMode(int mode, int) { color = mode; }
};
struct Loader {
    int missing, calls = 0;
    GETexture assets[13];
    GETexture* LoadTexture(const char* name, GETextureDescription d) {
        int index = calls++;
        assert(index < 13);
        if (index == 12) assert(std::strcmp(name, "textures\\cliffedge_5") == 0);
        assert(d.mPixelDepth == 16 && d.mHasAlpha && d.mCreateMIPMaps);
        return index == missing ? nullptr : &assets[index];
    }
};
Loader* gTextureManager = nullptr;
std::vector<GETexture*> gU4E8EF0;
struct TextureSet {
    GETexture ground;
    GETexture* GetTexture(long, long) { return &ground; }
};
struct GETextureCoordinate {
    GETextureCoordinate(float = 0, float = 0) {}
};
struct GETerrainMesh {
    struct GETMTilePass {
        GETexture* mTexture;
        GETextureCoordinate mUV[4];
        float mAlpha[4];
    };
    struct Tile {
        int mTextureSetID = 0;
        unsigned char mWaterInfo = 0;
    };
    int mSpaceTileCount = 0, invalidations = 0;
    Tile tiles[3][3];
    TextureSet set;
    std::vector<TextureSet*> mRegisteredTextureSets{&set};
    std::vector<GETexture*> mSpaceCliffTextures;
    bool GetIsSpaceMap() { return mSpaceTileCount != 0; }
    unsigned NumSpaceCliffTextures() { return mSpaceCliffTextures.size(); }
    void SetSpaceCliffTextures(std::vector<GETexture*>& textures) {
        assert(textures.size() == 13);
        for (auto* t : textures) assert(t && t->refs == 1 && t->alpha && t->color);
        mSpaceCliffTextures = textures;
        ++invalidations;
    }
    bool GetIsValidTile(long x, long y) { return x >= 0 && x < 3 && y >= 0 && y < 3; }
    Tile* GetTile(long x, long y) { assert(GetIsValidTile(x, y)); return &tiles[x][y]; }
    bool GetIsSpaceTile(long x, long y) { return GetTile(x, y)->mWaterInfo & 0x80; }
    unsigned long GetTilePasses(long, long, GETMTilePass (&)[5]);
};

#include "Terrain.inc"

static void CheckGround(GETerrainMesh& mesh, GETexture* edge = nullptr)
{
    GETerrainMesh::GETMTilePass passes[5];
    unsigned long count = mesh.GetTilePasses(1, 1, passes);
    assert(count == (edge ? 2 : 1));
    bool foundGround = false, foundEdge = false;
    for (unsigned long i = 0; i < count; ++i) {
        assert(passes[i].mTexture);
        foundGround |= passes[i].mTexture == &mesh.set.ground;
        foundEdge |= passes[i].mTexture == edge;
    }
    assert(foundGround && foundEdge == (edge != nullptr));
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Loader manager;
    manager.missing = std::atoi(argv[1]);
    GETerrainMesh mesh;
    mesh.GetTile(2, 2)->mWaterInfo = 0x8e; // report's neighboring tile
    CheckGround(mesh);
    mesh.mSpaceTileCount = 1;
    EEPrepareSpaceCliffTextures(mesh); // manager not yet available
    CheckGround(mesh);
    for (int n = 1; n <= 13; ++n) {
        mesh.mSpaceCliffTextures.resize(n, nullptr);
        CheckGround(mesh);
    }
    mesh.mSpaceCliffTextures.clear();
    GETerrainMesh::GETMTilePass passes[5];
    assert(mesh.GetTilePasses(2, 2, passes) == 0);
    gTextureManager = &manager;
    mesh.mSpaceTileCount = 0;
    EEPrepareSpaceCliffTextures(mesh);
    assert(manager.calls == 0);
    mesh.mSpaceTileCount = 1;
    EEPrepareSpaceCliffTextures(mesh);
    EEPrepareSpaceCliffTextures(mesh);
    if (manager.missing >= 0) {
        assert(manager.calls == manager.missing + 1 && mesh.invalidations == 0);
        assert(gU4E8EF0.empty() && mesh.mSpaceCliffTextures.empty());
        CheckGround(mesh);
    } else {
        assert(manager.calls == 13 && mesh.invalidations == 1);
        CheckGround(mesh, &manager.assets[12]);
        mesh.mSpaceTileCount = 0;
        CheckGround(mesh);
        GETerrainMesh next;
        next.mSpaceTileCount = 1;
        EEPrepareSpaceCliffTextures(next);
        assert(next.invalidations == 1 && manager.calls == 13);
        assert(next.mSpaceCliffTextures == mesh.mSpaceCliffTextures);
        CheckGround(next);
        for (auto* texture : gU4E8EF0) texture->Dereference();
    }
    for (auto& texture : manager.assets) assert(texture.refs == 0);
}
