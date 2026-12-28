#ifndef CRAFTSPRINT_GLTF_ANIMATION_PLAYER_HPP
#define CRAFTSPRINT_GLTF_ANIMATION_PLAYER_HPP
#include "GltfAnimation.hpp"
#include "GltfNodeHierarchy.hpp"
#include <cstddef>
#include <string>
#include <vector>
struct GltfNodePose {
 float translation[3], rotation[4], scale[3];
 GltfNodePose();
};
class GltfAnimationPlayer {
public:
 GltfAnimationPlayer();
 bool bind(const GltfNodeHierarchy*, const GltfAnimationMetadata*, char*, std::size_t);
 bool play(const std::string&, bool, char*, std::size_t);
 void stop();
 void update(float);
 bool sample(std::vector<GltfNodePose>*, char*, std::size_t) const;
 const std::string& activeClipName() const { return name; }
 float timeSeconds() const { return time; }
 bool isPlaying() const { return playing; }
 bool isFinished() const { return finished; }
private:
 const GltfNodeHierarchy* hierarchy;
 const GltfAnimationMetadata* metadata;
 std::size_t active;
 std::string name;
 float time, duration;
 bool looping, playing, finished;
};
#endif
