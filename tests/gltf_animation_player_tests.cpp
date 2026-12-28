#include "engine/assets/GltfAnimationPlayer.hpp"
#include <cmath>
#include <iostream>
#include <vector>
int main(){int fail=0;#define CHECK(x,s) do{bool ok=(x);std::cout<<(ok?"[PASS] ":"[FAIL] ")<<s<<"\n";if(!ok)++fail;}while(0)
GltfNodeHierarchy h;h.nodes.resize(1);GltfAnimationMetadata m;GltfAnimationClipInfo c;c.name="player.run.1";c.durationSeconds=1;
GltfAnimationChannelInfo a;a.targetNodeIndex=0;a.path=GltfAnimationPath::TRANSLATION;a.interpolation=GltfAnimationInterpolation::LINEAR;a.componentsPerKeyframe=3;a.keyframeTimes.push_back(0);a.keyframeTimes.push_back(1);float vals[]={0,0,0,4,2,-2};a.outputValues.assign(vals,vals+6);c.channels.push_back(a);m.clips.push_back(c);
GltfAnimationPlayer p;char e[160]={};CHECK(p.bind(&h,&m,e,sizeof(e)),"Controller binds node hierarchy and clips");CHECK(p.play("player.run.1",true,e,sizeof(e)),"Exact GLB clip starts");p.update(.5f);std::vector<GltfNodePose> poses;CHECK(p.sample(&poses,e,sizeof(e))&&std::fabs(poses[0].translation[0]-2)<.001f&&std::fabs(poses[0].translation[1]-1)<.001f,"Linear translation interpolation works");p.update(.75f);CHECK(std::fabs(p.timeSeconds()-.25f)<.001f,"Looping clip wraps time");CHECK(!p.play("player.missing",true,e,sizeof(e)),"Missing clip fails safely");CHECK(p.play("player.run.1",false,e,sizeof(e)),"One-shot clip starts");p.update(1.25f);CHECK(p.isFinished()&&!p.isPlaying()&&std::fabs(p.timeSeconds()-1)<.001f,"One-shot clamps to final pose");return fail?1:0;}
