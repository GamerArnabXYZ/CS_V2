#include "GltfAnimationPlayer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace {
const float E=1e-6f;
void err(char* p,std::size_t n,const char* s){if(p&&n)std::snprintf(p,n,"%s",s);}
float dot(const float*a,const float*b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3];}
void norm(float*q){float l=std::sqrt(dot(q,q));if(l>E)for(int i=0;i<4;++i)q[i]/=l;else{q[0]=q[1]=q[2]=0;q[3]=1;}}
void slerp(const float*a,const float*b,float t,float*out){float v[4]={b[0],b[1],b[2],b[3]};float d=dot(a,v);if(d<0){d=-d;for(int i=0;i<4;++i)v[i]=-v[i];}if(d>.9995f){for(int i=0;i<4;++i)out[i]=a[i]+t*(v[i]-a[i]);norm(out);return;}d=std::max(-1.f,std::min(1.f,d));float angle=std::acos(d),sn=std::sin(angle),x=std::sin((1-t)*angle)/sn,y=std::sin(t*angle)/sn;for(int i=0;i<4;++i)out[i]=x*a[i]+y*v[i];}
void decompose(const float*m,GltfNodePose&p){
 p.translation[0]=m[12];p.translation[1]=m[13];p.translation[2]=m[14];
 p.scale[0]=std::sqrt(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]);p.scale[1]=std::sqrt(m[4]*m[4]+m[5]*m[5]+m[6]*m[6]);p.scale[2]=std::sqrt(m[8]*m[8]+m[9]*m[9]+m[10]*m[10]);
 float x=p.scale[0]>E?p.scale[0]:1,y=p.scale[1]>E?p.scale[1]:1,z=p.scale[2]>E?p.scale[2]:1;
 float a=m[0]/x,b=m[4]/y,c=m[8]/z,d=m[1]/x,e=m[5]/y,f=m[9]/z,g=m[2]/x,h=m[6]/y,i=m[10]/z,tr=a+e+i;float*q=p.rotation;
 if(tr>0){float s=std::sqrt(tr+1)*2;q[3]=s*.25f;q[0]=(h-f)/s;q[1]=(c-g)/s;q[2]=(d-b)/s;}
 else if(a>e&&a>i){float s=std::sqrt(1+a-e-i)*2;q[3]=(h-f)/s;q[0]=s*.25f;q[1]=(b+d)/s;q[2]=(c+g)/s;}
 else if(e>i){float s=std::sqrt(1+e-a-i)*2;q[3]=(c-g)/s;q[0]=(b+d)/s;q[1]=s*.25f;q[2]=(f+h)/s;}
 else{float s=std::sqrt(1+i-a-e)*2;q[3]=(d-b)/s;q[0]=(c+g)/s;q[1]=(f+h)/s;q[2]=s*.25f;}norm(q);
}
bool sampleChannel(const GltfAnimationChannelInfo&c,float t,float*out){
 if(c.interpolation==GltfAnimationInterpolation::CUBICSPLINE||c.interpolation==GltfAnimationInterpolation::UNKNOWN||c.keyframeTimes.empty())return false;
 std::size_t n=c.keyframeTimes.size(),l=0,r=0;float u=0;
 if(t>=c.keyframeTimes.back())l=r=n-1;else if(t>c.keyframeTimes.front()){std::size_t lo=0,hi=n-1;while(hi-lo>1){std::size_t m=(lo+hi)/2;if(c.keyframeTimes[m]<=t)lo=m;else hi=m;}l=lo;r=c.interpolation==GltfAnimationInterpolation::STEP?lo:hi;if(r!=l)u=(t-c.keyframeTimes[l])/(c.keyframeTimes[r]-c.keyframeTimes[l]);}
 std::size_t k=c.componentsPerKeyframe,a=l*k,b=r*k;if(!k||c.outputValues.size()<(r+1)*k)return false;
 if(c.path==GltfAnimationPath::ROTATION&&r!=l)slerp(&c.outputValues[a],&c.outputValues[b],u,out);
 else{for(std::size_t j=0;j<k;++j)out[j]=c.outputValues[a+j]+u*(c.outputValues[b+j]-c.outputValues[a+j]);if(c.path==GltfAnimationPath::ROTATION)norm(out);}return true;
}
}
GltfNodePose::GltfNodePose(){translation[0]=translation[1]=translation[2]=0;rotation[0]=rotation[1]=rotation[2]=0;rotation[3]=1;scale[0]=scale[1]=scale[2]=1;}
GltfAnimationPlayer::GltfAnimationPlayer():hierarchy(nullptr),metadata(nullptr),active(static_cast<std::size_t>(-1)),time(0),duration(0),looping(true),playing(false),finished(false){}
bool GltfAnimationPlayer::bind(const GltfNodeHierarchy*h,const GltfAnimationMetadata*m,char*e,std::size_t n){
 stop();err(e,n,"");if(!h||!m||h->nodes.empty()){err(e,n,"A non-empty node hierarchy and animation metadata are required");return false;}
 for(std::size_t i=0;i<m->clips.size();++i)for(std::size_t j=0;j<m->clips[i].channels.size();++j){const GltfAnimationChannelInfo&c=m->clips[i].channels[j];if(c.targetNodeIndex>=h->nodes.size()){err(e,n,"Animation channel targets an invalid node");return false;}if(c.interpolation==GltfAnimationInterpolation::CUBICSPLINE||c.interpolation==GltfAnimationInterpolation::UNKNOWN){err(e,n,"GLB uses an interpolation mode not supported by this controller");return false;}}
 hierarchy=h;metadata=m;return true;
}
bool GltfAnimationPlayer::play(const std::string&clip,bool loop,char*e,std::size_t n){err(e,n,"");if(!hierarchy||!metadata){err(e,n,"Bind GLB data before playback");return false;}for(std::size_t i=0;i<metadata->clips.size();++i)if(metadata->clips[i].name==clip){active=i;name=clip;duration=metadata->clips[i].durationSeconds;time=0;looping=loop;playing=duration>0;finished=!playing;return true;}err(e,n,"Requested GLB animation clip was not found");return false;}
void GltfAnimationPlayer::stop(){active=static_cast<std::size_t>(-1);name.clear();time=duration=0;playing=finished=false;}
void GltfAnimationPlayer::update(float dt){if(!playing||!std::isfinite(dt)||dt<=0)return;time+=dt;if(looping&&duration>0)time=std::fmod(time,duration);else if(time>=duration){time=duration;playing=false;finished=true;}}
bool GltfAnimationPlayer::sample(std::vector<GltfNodePose>*out,char*e,std::size_t n)const{
 err(e,n,"");if(!out||!hierarchy||!metadata){err(e,n,"Pose output and bound GLB data are required");return false;}out->resize(hierarchy->nodes.size());for(std::size_t i=0;i<hierarchy->nodes.size();++i)decompose(hierarchy->nodes[i].localTransform,(*out)[i]);
 if(active>=metadata->clips.size())return true;const GltfAnimationClipInfo&clip=metadata->clips[active];
 for(std::size_t i=0;i<clip.channels.size();++i){const GltfAnimationChannelInfo&c=clip.channels[i];float v[4]={0,0,0,1};if(!sampleChannel(c,time,v)){err(e,n,"Animation channel could not be sampled");return false;}GltfNodePose&p=(*out)[c.targetNodeIndex];float*dst=nullptr;if(c.path==GltfAnimationPath::TRANSLATION)dst=p.translation;else if(c.path==GltfAnimationPath::ROTATION)dst=p.rotation;else if(c.path==GltfAnimationPath::SCALE)dst=p.scale;else continue;std::size_t expected=c.path==GltfAnimationPath::ROTATION?4:3;if(c.componentsPerKeyframe!=expected){err(e,n,"Animation channel component count does not match its path");return false;}for(std::size_t j=0;j<expected;++j)dst[j]=v[j];}
 return true;
}
