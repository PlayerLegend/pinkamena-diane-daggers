#pragma once

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <vector>

#include "SpatialHashPlane.hpp"

namespace godot {

class SquidTypeXtal : public MeshInstance3D {
  GDCLASS(SquidTypeXtal, MeshInstance3D);

public:
  static void _bind_methods() {};
};

class SquidType : public MeshInstance3D {
  GDCLASS(SquidType, MeshInstance3D);

public:
  String squid_name;
  int squid_health;
  PackedInt32Array squid_skulls;

  String get_squid_name() const { return squid_name; }
  void set_squid_name(const String &p_name) { squid_name = p_name; }

  int get_squid_health() const { return squid_health; }
  void set_squid_health(int p_health) { squid_health = p_health; }

  PackedInt32Array get_squid_skulls() const { return squid_skulls; }
  void set_squid_skulls(const PackedInt32Array &p_skulls) {
    squid_skulls = p_skulls;
  }

  static void _bind_methods();
};

class SquidSim : public Node3D {
  GDCLASS(SquidSim, Node3D)

  using SpatialHash = SpatialHashPlaneID<uint8_t, 128, 32>;

  SpatialHash spatial_hash;

  struct MMState {
    Ref<MultiMesh> multimesh;
    size_t count = 0;

    MMState(Ref<MultiMesh> mm) : multimesh(mm) {
      multimesh->set_instance_count(0);
      multimesh->set_transform_format(MultiMesh::TRANSFORM_3D);
      multimesh->set_use_custom_data(false);
      multimesh->set_use_colors(false);

      multimesh->set_instance_count(SpatialHash::MAX_NODES);
      multimesh->set_instance_transform(0, Transform3D{});
      multimesh->set_visible_instance_count(1);
    }

    void set_transform(Transform3D t) {
      multimesh->set_instance_transform(count++, t);
    }

    void finish_frame() {
      multimesh->set_visible_instance_count(count);
      count = 0;
    }
  };

  struct SquidTypeResolved {
    std::vector<Transform3D> xtals;
  };

  std::array<Vector3, SpatialHash::MAX_NODES> destination;

public:
};
} // namespace godot
