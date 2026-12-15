#include "XtalPickupSim.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/scene_tree.hpp>

using namespace godot;

void XtalPickupSim::_init_mm() {

  Ref<MultiMesh> mm = get_multimesh();

  mm->set_instance_count(0);
  mm->set_transform_format(MultiMesh::TRANSFORM_3D);
  mm->set_use_custom_data(false);
  mm->set_use_colors(false);

  mm->set_instance_count(MAX_XTALS);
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

void _get_group_positions(std::vector<Vector3> &result, SceneTree *tree,
                          const String &name) {

  result.resize(0);

  if (!tree)
    return;

  TypedArray<Node> avoid_targets = tree->get_nodes_in_group(name);

  for (auto node : avoid_targets) {
    Node3D *node_3d = Object::cast_to<Node3D>(node);

    if (node_3d)
      result.push_back(node_3d->get_global_position());
  }
}

const Vector3 *_get_nearest_target(const std::vector<Vector3> &targets,
                                   const Vector3 &position) {
  const Vector3 *result = nullptr;
  float best = INFINITY;

  for (const Vector3 &target : targets) {
    float dist2 = position.distance_squared_to(target);
    if (dist2 < best) {
      best = dist2;
      result = &target;
    }
  }

  return result;
}

void XtalPickupSim::_erase_move(int to, int from) {
  if (from == to)
    return;

  xtals[to] = xtals[from];
  Vector3 pos = spatial_hash.position[from];

  spatial_hash.insert(to, pos);
  spatial_hash.unlink(from);
}

void XtalPickupSim::erase(int xtal) {
  if (xtal < 0 || xtal >= xtal_count)
    return;

  int from = xtal_count - 1;
  if (from != xtal)
    _erase_move(xtal, from);
  else
    spatial_hash.unlink(xtal);

  xtal_count--;

  UtilityFunctions::print("Removed xtal ", xtal);
}

void XtalPickupSim::_physics_process(double delta) {
  if (physics_frame % 10 == 0) {
    _get_group_positions(players, get_tree(), "chase_targets");
    _get_group_positions(spiders, get_tree(), "spiders");
  }
  physics_frame++;
}

void XtalPickupSim::_process(double delta) {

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

  static const float damp_fac = 2.0 * Math::sqrt(2.0f);

  static const float stiffness = 10.0;
  static const float damping = 0.5 * damp_fac;

  std::vector<SpatialHash::NodeID> nearby;

  if (spiders.empty()) {
    for (size_t i = 0; i < xtal_count; i++) {
      const Vector3 &position = spatial_hash.position[i];
      XtalState &xtal = xtals[i];

      Vector3 avoid = spatial_hash.dir_to_centroid(i);

      if (!avoid.is_zero_approx())
        xtal.velocity -= delta * avoid / avoid.length_squared() * 10.0;

      const Vector3 *target_p = _get_nearest_target(players, position);

      if (target_p) {
        const Vector3 &target = *target_p;

        const Vector3 acceleration =
            stiffness * (target - position) - damping * xtal.velocity;

        xtal.velocity += acceleration * delta;
      }

      spatial_hash.insert(i, position + delta * xtal.velocity);

      mm->set_instance_transform(mm_count++,
                                 Transform3D{xtal.rotation, position});
    }
  } else {
    for (size_t i = 0; i < xtal_count; i++) {
      const Vector3 &position = spatial_hash.position[i];
      XtalState &xtal = xtals[i];

      const Vector3 *target_p = _get_nearest_target(spiders, position);

      if (target_p) {
        const Vector3 &target = *target_p;

        const Vector3 wishdir = (target - position).normalized();

        xtal.velocity = xtal.velocity.lerp(wishdir * 3.0, delta * 10.0);
      }

      spatial_hash.insert(i, position + delta * xtal.velocity);

      mm->set_instance_transform(mm_count++,
                                 Transform3D{xtal.rotation, position});
    }
  }

  mm->set_visible_instance_count(mm_count);
}

void XtalPickupSim::insert(Transform3D transform) {
  if (xtal_count >= MAX_XTALS)
    return;

  XtalState &xtal = xtals[xtal_count];

  xtal.rotation = transform.basis.get_rotation_quaternion();
  xtal.velocity = Vector3{};

  spatial_hash.insert(xtal_count, transform.origin);

  xtal_count++;
}

void XtalPickupSim::_bind_methods() {
  ClassDB::bind_method(D_METHOD("insert", "transform"), &XtalPickupSim::insert);
}
