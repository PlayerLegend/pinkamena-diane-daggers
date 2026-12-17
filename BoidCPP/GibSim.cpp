#include "GibSim.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/scene_tree.hpp>

using namespace godot;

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

  Ref<MultiMeshCount> mm = get_multimesh();

  if (!mm.is_valid())
    return;

  size_t mm_count = 0;

  for (size_t i = 0; i < gib_count; i++) {

    GibState &gib = gibs[i];

    gib.velocity.y -= 9.8 * delta;

    if (gib.position.y < -1.0) {
      gib_count--;
      gibs[i] = gibs[gib_count];
      i--;
      continue;
    } else {
      if (gib.position.y < 0.0) {
        if (gib.velocity.y < -1.0) {
          gib.velocity.y = -0.6 * gib.velocity.y;
        } else if (gib.velocity.y < 0.0) {
          gib.velocity = Vector3{0, (float)(-0.001 + 0.1 * gib.position.y), 0};
        }
      } else {
        static const Quaternion q_identity = Quaternion{0, 0, 0, 1};
        gib.rotation *= q_identity.slerp(gib.avelocity, delta);
      }
    }

    gib.position += gib.velocity * delta;

    mm->push(Transform3D{gib.rotation, gib.position}, Color{});
  }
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

  ClassDB::bind_method(D_METHOD("set_multimesh", "multimesh"),
                       &GibSim::set_multimesh);
  ClassDB::bind_method(D_METHOD("get_multimesh"), &GibSim::get_multimesh);

  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "multimesh",
                            PROPERTY_HINT_RESOURCE_TYPE, "MultiMeshCount"),
               "set_multimesh", "get_multimesh");
}
