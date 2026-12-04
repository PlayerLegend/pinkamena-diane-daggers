#pragma once

#include "BoidArrays.hpp"
#include "BoidNearest.hpp"

#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <stack>
#include <unordered_map>

namespace godot {
class BoidSound {
  Node *parent;

  const BoidArrays &arrays;

  struct BoidSoundType {
    const BoidArrays &arrays;

    static constexpr size_t voice_count = 32;
    uint8_t type_index;
    BoidNearest<voice_count> nearest;

    float idle_sound_length = 0;

    std::stack<AudioStreamPlayer3D *> free_voices;
    std::unordered_map<BoidID, AudioStreamPlayer3D *> used_voices;
    std::size_t stale_voice_count = 0;

    bool is_valid = false;

    void assign_voice(BoidID);

    void start_frame(const BoidArrays &arrays, Vector3 player);
    void insert(const BoidArrays &arrays, Vector3 player, BoidID boid);
    void finish_frame(const BoidArrays &arrays);

    void prune_voices(const BoidArrays &arrays);

    BoidSoundType(const BoidArrays &arrays, Node *parent, uint8_t type_index);
  };

  BoidSoundType *get_type(BoidID);

  std::vector<BoidSoundType> types;

public:
  void set_types(const TypedArray<const BoidType> &boid_types);
  void process(Vector3 player);

  BoidSound(const BoidArrays &arrays, Node *parent);
};
} // namespace godot
