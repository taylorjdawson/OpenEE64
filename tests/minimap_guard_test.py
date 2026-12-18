"""Run the real Ping body against controlled projections, independent of a live game."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1]
p = root / 'src/RTS Engine/Map/RTSMiniMap.cpp'
s=p.read_text()
i=s.index('void RTSMiniMap::Ping(')
body=s[i:s.index('\n}',i)+2]
pre=r"""
#include <cassert>
#include <cmath>
#include <cstdio>
#include <list>
struct GE2DPoint {
 float x,y;
 GE2DPoint(float a=0,float b=0):x(a),y(b){}
 float GetX()const{return x;}
 float GetY()const{return y;}
};
struct Projection {
 GE2DPoint projected;
 unsigned calls=0;
 void Apply(GE2DPoint,GE2DPoint& result){++calls;result=projected;}
};
struct RTSMiniMapCell {unsigned char mX,mY;};
struct RTSMiniMap{
 Projection mMapToCell;
 long mBattleFlagsWidth=64, mBattleFlagsHeight=64;
 unsigned char mBattleFlags[4096]={};
 std::list<RTSMiniMapCell> mBattleCells;
 void Ping(const GE2DPoint&);
};
"""
main=r"""
int main(){
 RTSMiniMap m;
 auto& proj=m.mMapToCell;
 proj.projected={10,10};
 m.Ping({-10000,-10000});m.Ping({-1,1});m.Ping({1,-1});m.Ping({NAN,0});m.Ping({0,NAN});
 assert(!proj.calls && m.mBattleCells.empty());
 for(float f: {-3968.f,-1.f,64.f,65536.f,INFINITY,-INFINITY,NAN}){
  proj.projected={f,31};m.Ping({0,0});
  proj.projected={31,f};m.Ping({0,0});
 }
 assert(m.mBattleCells.empty());
 for(auto v:m.mBattleFlags)assert(!v);
 for(int y=0;y<64;++y)for(int x=0;x<64;++x){
  proj.projected={x+0.999f,y+0.999f};
  m.Ping({1,1});assert(m.mBattleCells.back().mX==x && m.mBattleCells.back().mY==y);
  assert(m.mBattleFlags[64*y+x]==8);
  m.mBattleFlags[64*y+x]=1;
  m.Ping({1,1});assert(m.mBattleFlags[64*y+x]==8);
 }
 assert(m.mBattleCells.size()==4096);
 RTSMiniMap corner;
 corner.mMapToCell.projected={-0.000003f,-0.000002f};corner.Ping({0,0});
 assert(corner.mBattleCells.size()==1 && corner.mBattleFlags[0]==8);
 puts("PASS: 4096 valid cells, refresh without duplicates, corner rounding, 19 invalid input/projection cases");
}
"""
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'ping.cpp'; f.write_text(pre+body+main)
 subprocess.run(['clang++','-std=c++17','-O1','-fsanitize=address,undefined,float-cast-overflow','-fno-sanitize-recover=all',f,'-o',f.with_suffix('')],check=True)
 subprocess.run([f.with_suffix('')],check=True,timeout=10)
