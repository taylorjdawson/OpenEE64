"""Compare the two source trees with actual engine methods and a simulated pool."""
from pathlib import Path
import sys,subprocess,tempfile
base,trial=map(Path,sys.argv[1:3])
def method(path,signature):
    s=path.read_text(encoding='latin1')
    i=s.index(signature+'\n{')
    return s[i:s.index('\n}',i)+2]+'\n'
src=r'''
#include <cassert>
#include <cstdio>
#include <vector>
#include <set>
#include <string>
struct EEUnit; struct EEComplexUnit; struct EEPlayer;
struct RTSUnit {
    RTSUnit *mPrevious=nullptr,*mNext=nullptr;
    EEPlayer *mPlayer=nullptr;
    unsigned long mUnitID=0,mReferenceCount=0;
    long mTileX,mTileY; void *mTileNode,*mTile;
    bool mIsValid=false,mIsNodeFreed=false,mIsQueuedForDelete,mIsEditorSelected;
    void Reset(); void RemoveFromList(); void InsertAfter(RTSUnit*);
    void Reference(){++mReferenceCount;}
    void FreeNode(){mIsNodeFreed=true;}
};
struct EEUnit : RTSUnit { EEComplexUnit* mComplexUnit=nullptr; };
struct Pool {
    EEComplexUnit* slot=nullptr;
    void Delete(EEComplexUnit* p){assert(!slot);slot=p;}
    EEComplexUnit* take(EEComplexUnit* spare){auto* v=slot;slot=nullptr;return v?v:spare;}
};
struct EEComplexUnit : EEUnit {
    static inline Pool sMemoryPool;
    void LastDereference(); void Legacy();
    EEComplexUnit(){mComplexUnit=this;}
};
struct RTSPlayer {
    struct Bucket { EEUnit *mFirst=nullptr; unsigned long mCount=0; };
    Bucket mUnitBuckets[128];
    EEUnit *mFirstUnit=nullptr,*mLastUnit=nullptr;
    unsigned long mUnitCount=0;
    void InsertUnit(RTSUnit*);
};
struct EEPlayer: RTSPlayer {
    std::vector<EEUnit*> pending;
    unsigned long GetNumPendingUnits(){return pending.size();}
    EEUnit* GetPendingUnit(unsigned long i){return pending.at(i);}
};
struct EEUUUnitFunctor {
    std::vector<EEUnit*> seen,complex;
    void ApplyToUnit(EEUnit* u){assert(seen.size()<1000);seen.push_back(u);}
    void Apply(EEComplexUnit* u){complex.push_back(u);}
};
std::vector<std::string> faults;
void EEReportUnitFault(const char* event,unsigned long){faults.emplace_back(event);}
'''
for sig in ['void RTSUnit::Reset()', 'void RTSUnit::RemoveFromList()', 'void RTSUnit::InsertAfter(RTSUnit* inUnit)']:
    src+=method(trial/'src/RTS Engine/Units/RTSUnit.cpp',sig)
src+=method(trial/'src/RTS Engine/Player/RTSPlayer.cpp','void RTSPlayer::InsertUnit(RTSUnit* inUnit)')
for root in [base,trial]:
    body=method(root/'src/Empire Earth/Units/EEComplexUnit.cpp','void EEComplexUnit::LastDereference()')
    body+=method(root/'src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp','void EEForEachUnitOf(EEPlayer* inPlayer, EEUUUnitFunctor* inFunctor, bool inCalamities)')
    src+=body.replace('LastDereference','Legacy').replace('EEForEachUnitOf','LegacyWalk') if root==base else body
src+=r'''
void run(bool guarded) {
    faults.clear();
    EEPlayer p;
    EEComplexUnit nodes[412];
    int n=0;
    auto add=[&](unsigned long id){
        auto* u=EEComplexUnit::sMemoryPool.take(&nodes[n++]);
        u->Reset(); u->mUnitID=id; u->mIsValid=true; u->mReferenceCount=1;
        p.InsertUnit(u); --u->mReferenceCount;
        return u;
    };
    for (int i=0;i<206;++i)add(0x04000001+128*i);
    auto* a=add(0x04000839);
    for (int i=0;i<129;++i)add(0x04000002+128*i);
    auto* c=add(0x0400005e);
    auto* v=add(0x040000de);
    for (int i=0;i<72;++i)add(0x04000003+128*i);
    assert(p.mUnitCount==410 && v->mPrevious==c && v->mReferenceCount==1);
    // Inject an anomalous final release. Its actual origin in the match is unknown.
    if(guarded)v->LastDereference();else v->Legacy();
    auto* b=add(0x04000a39);
    assert(p.mUnitCount==411 && b->mPrevious==a);
    std::vector<RTSUnit*> fwd,rev;
    std::set<RTSUnit*> unique;
    RTSUnit* it=p.mFirstUnit;
    while(it && unique.insert(it).second){fwd.push_back(it);it=it->mNext;}
    int bad=0;
    for(RTSUnit* u=p.mLastUnit;u;u=u->mPrevious){
        assert(rev.size()<412);
        if(u->mNext!=(rev.empty()?nullptr:rev.back())){++bad;assert(rev.size()==72 && u==b);}
        rev.push_back(u);unique.insert(u);
    }
    EEUUUnitFunctor checked;
    EEForEachUnitOf(&p,&checked,false);
    assert(checked.seen==checked.complex && checked.seen.size()==fwd.size());
    for(size_t i=0;i<fwd.size();++i)assert(fwd[i]==checked.seen[i]);
    if(!guarded) {
        assert(v==b && it==b && fwd.size()==338 && fwd[207]==b && fwd[337]==c);
        assert(rev.size()==280 && bad==1 && unique.size()==410);
        assert(faults==std::vector<std::string>{"owner-link"});
        puts("Injected early release reproduces 338 -> 207, 131-cycle, reverse 280, union 410 of 411. Guard visits each reachable unit once.");
    } else {
        assert(v!=b && c->mNext==v && !it && fwd.size()==411 && rev.size()==411 && !bad);
        assert(faults==std::vector<std::string>{"still-owned"});
        for(int i=0;i<411;++i)assert(fwd[i]==rev[410-i]);
        EEUnit plain;
        p.pending={&nodes[411],&plain};
        EEUUUnitFunctor x,y;
        EEForEachUnitOf(&p,&x,true); LegacyWalk(&p,&y,true);
        assert(x.seen==y.seen && x.complex==y.complex && x.seen.size()==413 && x.complex.size()==412);
        puts("Patched release preserves 411 in both directions. Normal callback order and pending units match.");
    }
}
int main(){
    run(false);run(true);
    EEPlayer p; EEComplexUnit u;
    u.Reset();u.mIsValid=true;p.InsertUnit(&u);
    u.LastDereference();assert(!u.mIsNodeFreed && u.mReferenceCount==1);
    u.mNext=&u;
    EEUUUnitFunctor f;EEForEachUnitOf(nullptr,&f,true);EEForEachUnitOf(&p,&f,false);
    assert(f.seen.size()==1 && faults.back()=="owner-link");
    u.mNext=nullptr; p.mFirstUnit=p.mLastUnit=nullptr;u.mIsValid=false;
    u.LastDereference();u.LastDereference();
    assert(u.mIsNodeFreed && faults.back()=="duplicate-release" && u.sMemoryPool.take(nullptr)==&u);
    u.Reset(); u.LastDereference(); assert(u.sMemoryPool.take(nullptr)==&u);
    puts("Singleton protection, self-loop, normal release, double release and discarded load record passed.");
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'owner.cpp'
    cpp.write_text(src)
    subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-fsanitize=address,undefined','-fno-sanitize-recover=all',cpp,'-o',cpp.with_suffix('')],check=True)
    subprocess.run([cpp.with_suffix('')],check=True,timeout=10)
