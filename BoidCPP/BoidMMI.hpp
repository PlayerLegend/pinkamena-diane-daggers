#pragma once

#include "BoidDefs.hpp"
#include "BoidType.hpp"

#include <cstdint>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <vector>

namespace godot {
class BoidMMI : public Node {
  GDCLASS(BoidMMI, Node);
  // static constexpr int TRANSFORM_FLOATS = 12;
  struct MMIRef {
    Ref<MultiMesh> multimesh;
    size_t count = 0;
  };
  std::vector<MMIRef> multimeshes;

protected:
  static void _bind_methods() {}

public:
  void finish_frame();
  void set_types(TypedArray<BoidType> boid_types);

  // void start_type(uint16_t type_index);
  void set_transform(uint8_t type, float flash, const Transform3D &transform);
  // void finish_type(uint16_t type_index);

  void clear();
};
} // namespace godot
