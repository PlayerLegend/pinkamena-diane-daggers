#pragma once

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/vector3.hpp>

// Amanatides & Woo fast Voxel Traversal

namespace godot {
class TraversalAW {

public:
  using Voxel = int32_t;

private:
  Voxel voxel_end;
  float t_max;
  float t_delta;

public:
  Voxel voxel_step;
  Voxel voxel_step_01;
  Voxel voxel;

  TraversalAW(float begin, float end, float cell_size) {

    float direction = end - begin;

    voxel = std::floor(begin / cell_size);

    if (direction == 0.0f) {
      voxel_step = 1;
      voxel_step_01 = 1;
      t_max = INFINITY;
      t_delta = INFINITY;
      voxel_end = voxel;
    } else {
      if (direction > 0.0f) {
        voxel_step = 1;
        voxel_step_01 = 1;
      } else {
        voxel_step = -1;
        voxel_step_01 = 0;
      }

      const int32_t next_boundary = voxel_step > 0 ? voxel + 1 : voxel;
      t_max = (next_boundary * cell_size - begin) / direction;
      t_delta = cell_size / std::abs(direction);
      voxel_end = std::floor(end / cell_size) + voxel_step;
    }
  }

  void step() {
    t_max += t_delta;
    voxel += voxel_step;
  }

  bool is_better(const TraversalAW &other) const { return t_max < other.t_max; }

  bool is_finished() { return voxel == voxel_end; }
};

struct TraversalAW3D {
  TraversalAW x, y, z;

  TraversalAW3D(Vector3 begin, Vector3 end, float cell_size)
      : x(begin.x, end.x, cell_size), y(begin.y, end.y, cell_size),
        z(begin.z, end.z, cell_size) {}

  bool should_x() { return x.is_better(y) && x.is_better(z); }

  bool should_y() { return y.is_better(z); }
};

} // namespace godot
