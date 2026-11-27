#pragma once

#include "BoidArrays.hpp"

#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <unordered_map>

namespace godot {
class BoidSound : public Node {
  GDCLASS(BoidSound, Node)

  std::vector<AudioStreamPlayer3D *> free_voices;
  std::unordered_map<BoidID, AudioStreamPlayer3D *> used_voices;

public:
  void remove_boid(BoidID);
  void _ready() override;
  void place_sounds(BoidArrays *boid_arrays);
};
} // namespace godot
