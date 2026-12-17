"""Isolated pursuer search experiment. No app, profile, or match access."""
from pathlib import Path
import subprocess, tempfile, hashlib, sys
root=Path(sys.argv[1])
file='src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'
src=(root/file).read_text()
i=src.index("EEComplexUnit* EEGetPursuerOf(EEComplexUnit* inUnit)\n{")
j=src.index('\n}',i)+2
original=src[i:j]
print('Search function SHA-256',hashlib.sha256(original.encode()).hexdigest(),flush=True)
trial=(Path(sys.argv[2])/file).read_text()
k=trial.index("EEComplexUnit* EEGetPursuerOf(EEComplexUnit* inUnit)\n{")
candidate=trial[k:trial.index('\n}',k)+2]
assert 'pursuer-cycle' in candidate
prefix=r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <random>
struct EEComplexUnit;
struct EEUnit;
struct Link { EEUnit* mPrev=nullptr; EEUnit* mNext=nullptr; };
struct EEUnitGoal { virtual ~EEUnitGoal()=default; };
void EEReportUnitFault(const char*,unsigned long) {}
struct EEUnit { unsigned long mUnitID=0; Link node; Link* mTileNode=&node; EEComplexUnit* mComplexUnit=nullptr;
    long x=0,y=0; bool dummy=false;
    long GetTileX(){return x;} long GetTileY(){return y;}
    void GetNearestFootprintTile(EEUnit* u,long* a,long*b){*a=u->x;*b=u->y;}
};
struct EEComplexUnit: EEUnit { void* mLauncherClass=nullptr; EEUnitGoal* mGoalState=nullptr;
    EEComplexUnit(){mComplexUnit=this;} };
struct EEUGAttackUnit: EEUnitGoal { EEUnit* mTarget; };
struct EEUGGather: EEUnitGoal { EEComplexUnit* mResource; };
EEUnit* RTSDummyHead(EEUnit* u){return u && u->dummy ? u : nullptr;}
"""
main=r"""
int main(int argc,char** argv) {
    std::mt19937 rng(20261216);
    EEUnit head;head.dummy=true;
    EEUGAttackUnit atk;EEUGGather gather;
    if(argc==1){
        for(int t=0;t<1004;++t) {
            int n=t==0?1:t==1?65537:t==2?3:t==3?32769:1+rng()%350;
            int mid=t==3?0:t<=2?n/2:rng()%n;
            std::vector<EEComplexUnit> u(n);
            auto* target=&u[mid];atk.mTarget=target;gather.mResource=target;
            for(int i=0;i<n;i++){
                u[i].node.mPrev=i?&u[i-1]:&head;
                u[i].node.mNext=i+1<n?&u[i+1]:nullptr;
                u[i].x=t==2?1:rng()%200;u[i].y=t==2?0:rng()%200;
                if(t==2||rng()%4==1)u[i].mGoalState=&atk;
                else if(rng()%3==0)u[i].mGoalState=&gather;
            }
            auto* a=baseline(target); auto* b=guarded(target);
            assert(a==b);
            if(t==2)assert(a==&u[0]);
            if(t==0)assert(!a);
        }
        puts("1004 valid lists matched including equal distances and long lists");return 0;
    }
    if(argc==3 && std::strcmp(argv[2],"observed")==0) {
        // Reconstruct the two paths measured in the frozen game, using mock units.
        // The world head reaches 303 nodes. The search starts at index 57.
        std::vector<EEComplexUnit> u(696);
        auto* target=&u[57]; atk.mTarget=target;
        for(int i=0;i<303;i++) {
            u[i].node.mPrev=i?&u[i-1]:&head;
            u[i].node.mNext=i<302?&u[i+1]:nullptr;
        }
        // 22 steps backward to index 35. Its prev points outside the world
        // chain, then 393 nodes later the search returns to index 35.
        u[35].node.mPrev=&u[303];
        for(int i=303;i<696;i++){
            u[i].node.mNext=i==303?&u[35]:&u[i-1];
            u[i].node.mPrev=i==695?&u[35]:&u[i+1];
        }
        assert(u[34].node.mNext==&u[35] && u[35].node.mPrev!=&u[34]);
        u[45].mGoalState=&atk;
        if(argv[1][0]=='b') { return baseline(target) ? 3 : 6; }
        if(guarded(target)!=nullptr) return 4;
        // Healthy control with the same reachable forward chain.
        u[35].node.mPrev=&u[34];
        return baseline(target)==&u[45] && guarded(target)==&u[45] ? 0 : 5;
    }
    assert(argc==5);
    int n=std::atoi(argv[3]),back=std::atoi(argv[4]);bool prev=argv[2][0]=='p';
    std::vector<EEComplexUnit> u(n+1);
    auto* target=&u[0];atk.mTarget=target;
    for(int i=0;i<=n;i++) {
        auto* next=&u[i<n?i+1:back];
        if(prev)u[i].node.mPrev=next;else u[i].node.mNext=next;
        u[i].mGoalState=&atk;
    }
    auto* r=argv[1][0]=='b'?baseline(target):guarded(target);
    return r?2:0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    cpp=Path(tmp)/'case.cpp';ex=Path(tmp)/'case'
    cpp.write_text(prefix+'\n'+original.replace('EEGetPursuerOf','baseline')+'\n'+candidate.replace('EEGetPursuerOf','guarded')+'\n'+main)
    subprocess.run(['clang++','-std=c++17','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Wall','-Wextra',str(cpp),'-o',str(ex)],check=True)
    subprocess.run([ex],check=True,timeout=10)
    for direction in ['prev','next']:
        for n,back in [(1,1),(2,1),(23,7),(8,0)]:
            args=[direction,str(n),str(back)]
            try:subprocess.run([ex,'baseline',*args],check=True,timeout=0.4)
            except subprocess.TimeoutExpired:pass
            else:raise RuntimeError('unexpected baseline completion')
            subprocess.run([ex,'guarded',*args],check=True,timeout=1)
            print(direction,n,back,'baseline timed out, guarded returned no target',flush=True)
    try:
        result=subprocess.run([ex,'baseline','observed'],timeout=1)
    except subprocess.TimeoutExpired:pass
    else:raise RuntimeError('baseline unexpectedly exited, code '+str(result.returncode))
    subprocess.run([ex,'guarded','observed'],check=True,timeout=1)
    print('Observed topology: baseline timed out, guard returned no target, healthy control matched.')
print('Offline search tests only. No multiplayer simulation or app changes.')
