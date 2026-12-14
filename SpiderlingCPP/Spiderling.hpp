#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "SpatialHashPlane.hpp"
#include "SpiderlingDefs.hpp"

namespace godot {
class SpiderlingSim : public Node {
  GDCLASS(SpiderlingSim, Node)

  SpatialHashPlaneID<MAX_SPIDERLINGS, 128> spatial_hash;

  std::array<Vector3, MAX_SPIDERLINGS> velocity;

public:
  void _process(double delta) override;
};
} // namespace godot
