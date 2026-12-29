#include "PlayerModelRuntime.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>
namespace {
const std::size_t INVALID_NODE=static_cast<std::size_t>(-1);
void setError(char* p,std::size_t n,const char* s){if(p&&n)std::snprintf(p,n,"%s",s?s:"Player model error");}
Mat4 poseMatrix(const GltfNodePose&p){
 const float x=p.rotation[0],y=p.rotation[1],z=p.rotation[2],w=p.rotation[3];
 const float sx=p.scale[0],sy=p.scale[1],sz=p.scale[2];Mat4 m;
 m.m[0]=(1-2*y*y-2*z*z)*sx;m.m[1]=(2*x*y+2*w*z)*sx;m.m[2]=(2*x*z-2*w*y)*sx;
 m.m[4]=(2*x*y-2*w*z)*sy;m.m[5]=(1-2*x*x-2*z*z)*sy;m.m[6]=(2*y*z+2*w*x)*sy;
 m.m[8]=(2*x*z+2*w*y)*sz;m.m[9]=(2*y*z-2*w*x)*sz;m.m[10]=(1-2*x*x-2*y*y)*sz;
 m.m[12]=p.translation[0];m.m[13]=p.translation[1];m.m[14]=p.translation[2];return m;
}
void transformPoint(const Mat4&m,const float*in,float*out){
 out[0]=m.m[0]*in[0]+m.m[4]*in[1]+m.m[8]*in[2]+m.m[12];
 out[1]=m.m[1]*in[0]+m.m[5]*in[1]+m.m[9]*in[2]+m.m[13];
 out[2]=m.m[2]*in[0]+m.m[6]*in[1]+m.m[10]*in[2]+m.m[14];
}
bool resolveWorldNode(std::size_t index,const GltfNodeHierarchy&hierarchy,
 const std::vector<GltfNodePose>&localPoses,std::vector<Mat4>*worldMatrices,
 std::vector<unsigned char>*state){
 if(index>=hierarchy.nodes.size()||index>=localPoses.size()||!worldMatrices||!state)return false;
 if((*state)[index]==2)return true;
 if((*state)[index]==1)return false;
 (*state)[index]=1;
 Mat4 local=poseMatrix(localPoses[index]);
 const std::size_t parent=hierarchy.nodes[index].parentIndex;
 if(parent!=INVALID_NODE){
  if(parent>=hierarchy.nodes.size()||!resolveWorldNode(parent,hierarchy,localPoses,worldMatrices,state))return false;
  (*worldMatrices)[index]=(*worldMatrices)[parent];
  (*worldMatrices)[index].multiply(local);
 }else (*worldMatrices)[index]=local;
 (*state)[index]=2;
 return true;
}
}
PlayerModelRuntime::PlayerModelRuntime():hasModel(false),gpuContextReady(false),alphaMasked(true),alphaCutoff(.5f){}
bool PlayerModelRuntime::load(const void*bytes,std::size_t byteCount,char*error,std::size_t errorCapacity){
 setError(error,errorCapacity,"");hasModel=false;parts.clear();GltfAssetSummary summary;
 if(!inspectGlb(bytes,byteCount,&summary,error,errorCapacity))return false;
 if(summary.imageCount!=1||summary.hasExternalImages||summary.hasExternalBuffers||!summary.hasAlphaMask||
    summary.hasAlphaBlend||summary.hasAlphaOpaque||summary.hasMultipleAlphaCutoffs||summary.skinCount!=0){
  setError(error,errorCapacity,"Player GLB must use one embedded PNG, alpha-mask materials and node-transform animation (no skin joints)");return false;
 }
 std::vector<GltfNodeMeshData> nodeMeshes;GltfNodeHierarchy nextHierarchy;GltfAnimationMetadata nextAnimations;
 GltfEmbeddedImageData embedded;DecodedImageRGBA nextSkin;
 if(!loadGlbNodeMeshes(bytes,byteCount,&nodeMeshes,error,errorCapacity)||
    !extractGlbNodeHierarchy(bytes,byteCount,&nextHierarchy,error,errorCapacity)||
    !inspectGlbAnimations(bytes,byteCount,&nextAnimations,error,errorCapacity)||
    !loadGlbEmbeddedImage(bytes,byteCount,0,&embedded,error,errorCapacity))return false;
 if(embedded.mimeType!="image/png"||!decodePngRgba(embedded.bytes.data(),embedded.bytes.size(),&nextSkin,error,errorCapacity)){
  setError(error,errorCapacity,"Player GLB skin must be an embedded PNG");return false;
 }
 if(nextAnimations.clips.empty()){setError(error,errorCapacity,"Player GLB contains no animation clips");return false;}
 hierarchy=nextHierarchy;animations=nextAnimations;
 if(!animationPlayer.bind(&hierarchy,&animations,error,errorCapacity))return false;
 animationPlayer.play("player.idle.1",true,0,0);
 skin=nextSkin;parts.clear();
 for(std::size_t i=0;i<nodeMeshes.size();++i){
  if(nodeMeshes[i].nodeIndex>=hierarchy.nodes.size())continue;
  std::unique_ptr<NodePart> part(new NodePart());part->nodeIndex=nodeMeshes[i].nodeIndex;
  part->mesh=nodeMeshes[i].mesh;parts.push_back(std::move(part));
 }
 alphaMasked=true;alphaCutoff=summary.alphaCutoff;hasModel=!parts.empty();
 if(!hasModel){setError(error,errorCapacity,"Player GLB has no renderable node meshes");return false;}
 if(!calculateNormalization(error,errorCapacity)){hasModel=false;parts.clear();return false;}
 if(gpuContextReady)surfaceCreated();return true;
}
bool PlayerModelRuntime::buildWorldMatrices(const std::vector<GltfNodePose>&localPoses,std::vector<Mat4>*worldMatrices)const{
 if(!worldMatrices||localPoses.size()!=hierarchy.nodes.size())return false;
 worldMatrices->resize(hierarchy.nodes.size());
 hierarchyStateScratch.assign(hierarchy.nodes.size(),0);
 for(std::size_t i=0;i<hierarchy.nodes.size();++i)
  if(!resolveWorldNode(i,hierarchy,localPoses,worldMatrices,&hierarchyStateScratch))return false;
 return true;
}
bool PlayerModelRuntime::calculateNormalization(char*error,std::size_t errorCapacity){
 if(!animationPlayer.sample(&poses,error,errorCapacity))return false;std::vector<Mat4>world;
 if(!buildWorldMatrices(poses,&world)){setError(error,errorCapacity,"Player node hierarchy contains a cycle or invalid parent");return false;}
 float minX=1e30f,minY=1e30f,minZ=1e30f,maxX=-1e30f,maxY=-1e30f,maxZ=-1e30f;
 for(std::size_t p=0;p<parts.size();++p){const NodePart&part=*parts[p];const Mat4&t=world[part.nodeIndex];
  for(std::size_t v=0;v<part.mesh.vertices.size();++v){float q[3];transformPoint(t,part.mesh.vertices[v].position,q);
   minX=std::min(minX,q[0]);maxX=std::max(maxX,q[0]);minY=std::min(minY,q[1]);maxY=std::max(maxY,q[1]);minZ=std::min(minZ,q[2]);maxZ=std::max(maxZ,q[2]);}
 }
 const float height=maxY-minY;if(!(height>1e-4f)||!std::isfinite(height)){setError(error,errorCapacity,"Player model has invalid height");return false;}
 const float factor=1.6f/height;normalization=Mat4::scale(factor,factor,factor);
 normalization.multiply(Mat4::translate(-(minX+maxX)*.5f,-minY,-(minZ+maxZ)*.5f));return true;
}
bool PlayerModelRuntime::setSkinTexturePng(const unsigned char*bytes,std::size_t byteCount,char*error,std::size_t errorCapacity){
 if(!hasModel){setError(error,errorCapacity,"Load the player GLB before changing its skin");return false;}
 TextureAsset candidate;if(!loadExternalPngTexture(bytes,byteCount,skin.width,skin.height,&candidate,error,errorCapacity))return false;
 if(gpuContextReady)for(std::size_t i=0;i<parts.size();++i)
  if(parts[i]->renderer.isReady()&&!parts[i]->renderer.replaceTexture(candidate.image,error,errorCapacity))return false;
 skin=candidate.image;return true;
}
void PlayerModelRuntime::surfaceCreated(){
 gpuContextReady=true;if(!hasModel)return;
 for(std::size_t i=0;i<parts.size();++i){if(!parts[i]->renderer.initialize())continue;char e[192]={};
  if(!parts[i]->renderer.upload(parts[i]->mesh,skin,alphaMasked,alphaCutoff,e,sizeof(e)))
   std::fprintf(stderr,"CraftSprint: player node %u upload failed: %s\n",static_cast<unsigned>(parts[i]->nodeIndex),e);}
}
void PlayerModelRuntime::update(float dt){animationPlayer.update(dt);}
bool PlayerModelRuntime::playAnimation(const std::string&name,bool loop,char*error,std::size_t capacity){return animationPlayer.play(name,loop,error,capacity);}
bool PlayerModelRuntime::hasClip(const std::string&name)const{for(std::size_t i=0;i<animations.clips.size();++i)if(animations.clips[i].name==name)return true;return false;}
bool PlayerModelRuntime::isReady()const{if(!hasModel||parts.empty())return false;for(std::size_t i=0;i<parts.size();++i)if(!parts[i]->renderer.isReady())return false;return true;}
void PlayerModelRuntime::draw(const Mat4&vp,const Vec3&position,float scale)const{
 if(!isReady())return;
 char e[128]={};
 if(!animationPlayer.sample(&drawPoseScratch,e,sizeof(e)))return;
 if(!buildWorldMatrices(drawPoseScratch,&drawWorldScratch))return;
 Mat4 root=Mat4::translate(position.x,position.y,position.z);
 root.multiply(Mat4::scale(scale,scale,scale));
 root.multiply(normalization);
 for(std::size_t i=0;i<parts.size();++i){
  Mat4 model=root;
  model.multiply(drawWorldScratch[parts[i]->nodeIndex]);
  parts[i]->renderer.draw(vp,model);
 }
}
