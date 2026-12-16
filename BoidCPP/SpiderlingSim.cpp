#include "SpiderlingSim.hpp"
#include "Physics.hpp"
#include "SpiderlingState.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/scene_tree.hpp>

using namespace godot;

void SpiderlingSim::_init_mm() {

  Ref<MultiMesh> mm = get_multimesh();

  mm->set_instance_count(0);
  mm->set_transform_format(MultiMesh::TRANSFORM_3D);
  mm->set_use_custom_data(false);
  mm->set_use_colors(false);

  mm->set_instance_count(MAX_SPIDERLINGS);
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

void SpiderlingSim::_physics_process(double delta) {
  if (physics_frame % 10 == 0)
    _get_group_positions(chase_targets, get_tree(), "chase_targets");

  physics_frame++;
}

void SpiderlingSim::_process(double delta) {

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

  for (size_t i = 0; i < spiderling_count; i++) {

    const Vector3 &position = spatial_hash.position[i];

    flash[i] = Math::max<float>(0, flash[i] - delta);
    walk_time[i] -= delta;

    if (walk_time[i] < 0) {
      walk_time[i] = UtilityFunctions::randf_range(0.4, 0.7);
      const Vector3 *target = _get_nearest_target(chase_targets, position);
      Vector3 direction = *target - position;
      direction.y = 0;
      if (velocity[i].dot(direction) > 0)
        velocity[i] = randvel(SPIDERLING_SPEED);
      else
        velocity[i] = direction.normalized() * SPIDERLING_SPEED;
    }

    Vector3 new_pos = spatial_hash.position[i] + velocity[i] * delta;

    spatial_hash.insert(i, new_pos);

    mm->set_instance_transform(mm_count++, get_spiderling_transform(i));
  }

  mm->set_visible_instance_count(mm_count);
}

void SpiderlingSim::_erase_move(int to, int from) {
  if (from == to)
    return;

  velocity[to] = velocity[from];
  health[to] = health[from];
  flash[to] = flash[from];

  Vector3 pos = spatial_hash.position[from];

  spatial_hash.insert(to, pos);
  spatial_hash.unlink(from);
}

void SpiderlingSim::erase(NodeID spiderling) {

  if (spiderling >= spiderling_count)
    return;
  Ref<SpiderlingState> state = memnew(SpiderlingState);

  state->health = health[spiderling];
  state->velocity = velocity[spiderling];
  state->transform = get_spiderling_transform(spiderling);

  Ref<MultiMesh> mm = get_multimesh();

  if (mm.is_valid())
    state->mesh = mm->get_mesh();

  NodeID from = spiderling_count - 1;
  if (from != spiderling)
    _erase_move(spiderling, from);
  else
    spatial_hash.unlink(spiderling);

  spiderling_count--;

  emit_signal("spiderling_removed", state);

  UtilityFunctions::print("Removed spiderling ", spiderling);
}

bool SpiderlingSim::raycast_attack(Vector3 origin, Vector3 direction) {

  std::vector<NodeID> ids;

  spatial_hash.walk(ids, origin, origin + direction);

  real_t best = INFINITY;

  NodeID target = SpatialHash::NODE_NULL;

  for (auto id : ids) {
    real_t dist = segment_sphere_intersect(origin, origin + direction,
                                           spatial_hash.position[id],
                                           spatial_hash.get_node_size());

    if (dist < best) {
      best = dist;
      target = id;
    }
  }

  // NodeID target = spatial_hash.raycast(origin, direction);

  if (target == SpatialHash::NODE_NULL)
    return false;

  health[target] -= 1;

  if (health[target] == 0) {
    erase(target);
  } else {
    flash[target] = 1.0 / 20.0;
  }

  return true;
}

void SpiderlingSim::create_spiderling(Vector3 position) {
  if (spiderling_count >= MAX_SPIDERLINGS)
    return;

  position.y = 0;

  NodeID spiderling = spiderling_count++;

  spatial_hash.insert(spiderling, position);
  walk_time[spiderling] = UtilityFunctions::randf_range(0.3, 0.5);
  velocity[spiderling] = randvel(SPIDERLING_SPEED);
  health[spiderling] = 3;
}

void SpiderlingSim::_bind_methods() {
  ClassDB::bind_method(D_METHOD("create_spiderling", "position"),
                       &SpiderlingSim::create_spiderling);
  ClassDB::bind_method(D_METHOD("raycast_attack", "origin", "direction"),
                       &SpiderlingSim::raycast_attack);

  ADD_SIGNAL(MethodInfo("spiderling_removed",
                        PropertyInfo(Variant::OBJECT, "spiderling_state",
                                     PROPERTY_HINT_NONE, "SpiderlingState")));
}
