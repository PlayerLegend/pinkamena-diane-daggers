#include "GibSim.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/scene_tree.hpp>

using namespace godot;

void GibSim::_init_mm() {

  Ref<MultiMesh> mm = get_multimesh();

  mm->set_instance_count(0);
  mm->set_transform_format(MultiMesh::TRANSFORM_3D);
  mm->set_use_custom_data(false);
  mm->set_use_colors(false);

  mm->set_instance_count(MAX_GIBS);
  mm->set_instance_transform(0, Transform3D{});
  mm->set_visible_instance_count(1);
}

static Vector3 randvel(float length) {
  Vector3 result;
  result.x = UtilityFunctions::randf_range(-1.0, 1.0);
  result.y = 0;
  result.z = UtilityFunctions::randf_range(-1.0, 1.0);

  return result.normalized() * length;
}

void GibSim::_process(double delta) {

  if (Engine::get_singleton()->is_editor_hint())
    return;

  if (init_frames > 0) {
    init_frames--;
    if (!did_init) {
      did_init = true;
      _init_mm();
    }
  }

  Ref<MultiMesh> mm = get_multimesh();

  size_t mm_count = 0;

  for (size_t i = 0; i < gib_count; i++) {

    GibState &gib = gibs[i];

    gib.velocity.y -= 9.8 * delta;

    if (gib.position.y < -1.0) {
      gib_count--;
      gibs[i] = gibs[gib_count];
      i--;
      continue;
    } else if (gib.position.y < 0.0 && gib.velocity.y < 0.0) {
      if (gib.velocity.y < -1.0) {
        gib.velocity.y = -0.6 * gib.velocity.y;
        static const Quaternion q_identity = Quaternion{0, 0, 0, 1};
        gib.rotation *= q_identity.slerp(gib.avelocity, delta);
      } else {
        gib.velocity = Vector3{0, (float)(-0.01 + 0.1 * gib.position.y), 0};
      }
    }

    gib.position += gib.velocity * delta;

    mm->set_instance_transform(mm_count++,
                               Transform3D{gib.rotation, gib.position});
  }

  mm->set_visible_instance_count(mm_count);
}

static Quaternion get_random_avelocity(float rate) {
  Vector3 axis = {
      (float)UtilityFunctions::randf_range(-1, 1),
      (float)UtilityFunctions::randf_range(-1, 1),
      (float)UtilityFunctions::randf_range(-1, 1),
  };
  axis = axis.normalized();

  return Quaternion(axis, rate);
}

static Quaternion get_random_rotation() {
  static constexpr float PI = 3.14159;
  Vector3 euler = {
      (float)UtilityFunctions::randf_range(-PI, PI),
      (float)UtilityFunctions::randf_range(-PI, PI),
      (float)UtilityFunctions::randf_range(-PI, PI),
  };

  return Quaternion::from_euler(euler);
}

void GibSim::create_gib(Vector3 position, Vector3 velocity) {
  if (gib_count >= MAX_GIBS)
    return;

  GibState &gib = gibs[gib_count++];

  gib.position = position;
  gib.velocity = velocity;
  gib.rotation = get_random_rotation();
  gib.avelocity =
      get_random_avelocity(UtilityFunctions::randf_range(0.05, 4.0));
}

void GibSim::_bind_methods() {
  ClassDB::bind_method(D_METHOD("create_gib", "position", "velocity"),
                       &GibSim::create_gib);
}
