#pragma once

#include "BoidNearest.hpp"

#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace node_sound {

using Vector3 = godot::Vector3;
using AudioStreamPlayer3D = godot::AudioStreamPlayer3D;

template <typename NodeID, size_t voice_count> class NodeSound {
  std::array<godot::AudioStreamPlayer3D *, voice_count> voices;
  nearest::NodeNearestSingle<NodeID, voice_count> nearest;

public:
  // void refresh(const Vector3 *node_positions, NodeID node_count) {
  //   nearest.refresh(node_positions, node_count);
  // }

  void set_position(const Vector3 &pos) { nearest.set_position(pos); }

  void insert(NodeID node, const Vector3 &position) {
    nearest.insert(node, position);
  }

  void move_players(const Vector3 *positions, NodeID node_count) {

    nearest.refresh(positions, node_count);

    for (size_t i = 0, max = nearest.size(); i < max; i++) {
      AudioStreamPlayer3D *player = voices[i];

      player->set_global_position(positions[nearest.get_node(i)]);

      if (!player->is_playing())
        player->play();
    }

    for (size_t i = nearest.size(), max = voice_count; i < max; i++) {
      AudioStreamPlayer3D *player = voices[i];

      if (player->is_playing())
        player->stop();
    }
  }

  void set_stream(godot::Ref<godot::AudioStream> stream) {
    for (size_t i = 0, max = voice_count; i < max; i++)
      voices[i]->set_stream(stream);
  }

  NodeSound(godot::Node *parent) {
    for (size_t i = 0; i < voice_count; i++) {
      AudioStreamPlayer3D *player = memnew(AudioStreamPlayer3D);
      parent->add_child(player);
      voices[i] = player;
    }
  }
};
} // namespace node_sound
