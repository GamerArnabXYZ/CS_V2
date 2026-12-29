#ifndef CRAFTSPRINT_PLAYER_MODEL_RUNTIME_HPP
#define CRAFTSPRINT_PLAYER_MODEL_RUNTIME_HPP
#include "GltfAnimationPlayer.hpp"
#include "GltfAsset.hpp"
#include "GltfNodeHierarchy.hpp"
#include "TextureAsset.hpp"
#include "../render/TexturedMeshRenderer.hpp"
#include <memory>
#include <vector>
class PlayerModelRuntime {
public:
 PlayerModelRuntime();
 bool load(const void*,std::size_t,char*,std::size_t);
 bool setSkinTexturePng(const unsigned char*,std::size_t,char*,std::size_t);
 void surfaceCreated();
 void update(float);
 bool playAnimation(const std::string&,bool,char*,std::size_t);
 void draw(const Mat4&,const Vec3&,float)const;
 bool isReady()const;
 bool hasClip(const std::string&)const;
 bool isAnimationFinished()const{return animationPlayer.isFinished();}
 const std::string& activeAnimation()const{return animationPlayer.activeClipName();}
 std::size_t meshPartCount()const{return parts.size();}
private:
 struct NodePart {std::size_t nodeIndex;GltfStaticMeshData mesh;TexturedMeshRenderer renderer;NodePart():nodeIndex(0){}};
 GltfNodeHierarchy hierarchy;
 GltfAnimationMetadata animations;
 GltfAnimationPlayer animationPlayer;
 std::vector<std::unique_ptr<NodePart> > parts;
 std::vector<GltfNodePose> poses;
 // Reused render-thread scratch buffers avoid per-frame heap allocations.
 mutable std::vector<GltfNodePose> drawPoseScratch;
 mutable std::vector<Mat4> drawWorldScratch;
 mutable std::vector<unsigned char> hierarchyStateScratch;
 DecodedImageRGBA skin;
 Mat4 normalization;
 bool hasModel,gpuContextReady,alphaMasked;
 float alphaCutoff;
 bool buildWorldMatrices(const std::vector<GltfNodePose>&,std::vector<Mat4>*)const;
 bool calculateNormalization(char*,std::size_t);
};
#endif
