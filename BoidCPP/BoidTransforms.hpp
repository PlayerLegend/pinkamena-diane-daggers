#pragma once

#include "BoidDefs.hpp"
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace godot {

class BoidTransforms {

  static constexpr uint8_t TRANSFORM_FLOATS = 12;

  float *ptr;

public:
  PackedFloat32Array f32;
  Transform3D get(BoidID boid) const {
    const float *t = ptr + boid * TRANSFORM_FLOATS;

    return Transform3D(Basis(t[0], t[1], t[2],   // row 0
                             t[4], t[5], t[6],   // row 1
                             t[8], t[9], t[10]), // row 2
                       Vector3{t[3], t[7], t[11]});
  }
  void set(BoidID boid, const Transform3D &xform) {

    float *t = ptr + boid * TRANSFORM_FLOATS;

    const Basis &b = xform.basis;
    const Vector3 &o = xform.origin;

    t[0] = b.rows[0].x;
    t[1] = b.rows[0].y;
    t[2] = b.rows[0].z;
    t[3] = o.x;
    t[4] = b.rows[1].x;
    t[5] = b.rows[1].y;
    t[6] = b.rows[1].z;
    t[7] = o.y;
    t[8] = b.rows[2].x;
    t[9] = b.rows[2].y;
    t[10] = b.rows[2].z;
    t[11] = o.z;
  }

  Vector3 pos(BoidID boid) const {
    float *t = ptr + boid * TRANSFORM_FLOATS;
    return Vector3{t[3], t[7], t[11]};
  }

  BoidTransforms() {
    f32.resize(MAX_BOIDS * TRANSFORM_FLOATS);
    ptr = f32.ptrw();
  }
};
} // namespace godot
