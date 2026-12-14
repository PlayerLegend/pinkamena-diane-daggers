#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "SpiderlingDefs.hpp"

namespace godot {
class SpiderlingSim : public Node {
  GDCLASS(SpiderlingSim, Node)

  std::array<Vector3, MAX_SPIDERLINGS> position;
  std::array<Vector3, MAX_SPIDERLINGS> velocity;

private:
};
} // namespace godot
