#include "engine/assets/GltfAnimationPlayer.hpp"
#include <cmath>
#include <iostream>
#include <vector>
namespace { int failures=0; void check(bool ok,const char*s){std::cout<<(ok?"[PASS] ":"[FAIL] ")<<s<<"\n";if(!ok)++failures;} }
int main(){
 GltfNodeHierarchy h;h.nodes.resize(1);GltfAnimationMetadata m;GltfAnimationClipInfo c;c.name="player.run.1";c.durationSeconds=1;
 GltfAnimationChannelInfo a;a.targetNodeIndex=0;a.path=GltfAnimationPath::TRANSLATION;a.interpolation=GltfAnimationInterpolation::LINEAR;a.componentsPerKeyframe=3;a.keyframeTimes.push_back(0);a.keyframeTimes.push_back(1);float vals[]={0,0,0,4,2,-2};a.outputValues.assign(vals,vals+6);c.channels.push_back(a);m.clips.push_back(c);
 GltfAnimationPlayer p;char e[160]={};check(p.bind(&h,&m,e,sizeof(e)),"Controller binds node hierarchy and clips");check(p.play("player.run.1",true,e,sizeof(e)),"Exact GLB clip starts");p.update(.5f);std::vector<GltfNodePose> poses;check(p.sample(&poses,e,sizeof(e))&&std::fabs(poses[0].translation[0]-2)<.001f&&std::fabs(poses[0].translation[1]-1)<.001f,"Linear translation interpolation works");p.update(.75f);check(std::fabs(p.timeSeconds()-.25f)<.001f,"Looping clip wraps time");check(!p.play("player.missing",true,e,sizeof(e)),"Missing clip fails safely");check(p.play("player.run.1",false,e,sizeof(e)),"One-shot clip starts");p.update(1.25f);check(p.isFinished()&&!p.isPlaying()&&std::fabs(p.timeSeconds()-1)<.001f,"One-shot clamps to final pose");return failures?1:0;
}