#include "XtalPickupSim.hpp"

#include <algorithm>
#include <functional>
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

void XtalPickupSim::_get_players(std::vector<Player> &result, SceneTree *tree) {

  result.resize(0);

  if (!tree)
    return;

  TypedArray<Node> avoid_targets = tree->get_nodes_in_group("xtal_players");

  for (auto node : avoid_targets) {
    XtalPickupPlayer *player = Object::cast_to<XtalPickupPlayer>(node);

    if (player) {
      Vector3 position = player->get_global_position();
      player->set_xtals(player->xtals + absorb(position, 1.0));
      result.push_back({position, player->attract_force});
    }
  }
};

void XtalPickupSim::_get_spiders(std::vector<Vector3> &result,
                                 SceneTree *tree) {

  result.resize(0);

  if (!tree)
    return;

  TypedArray<Node> avoid_targets = tree->get_nodes_in_group("xtal_spiders");

  for (auto node : avoid_targets) {
    XtalPickupSpider *spider = Object::cast_to<XtalPickupSpider>(node);

    if (spider && spider->is_visible()) {
      Vector3 position = spider->get_global_position();
      spider->set_xtals(spider->xtals + absorb(position, 1.0));
      result.push_back(spider->get_global_position());
    }
  }
}

const XtalPickupSim::Player *
XtalPickupSim::_get_nearest_player(const Vector3 &position) {
  const Player *result = nullptr;
  float best = INFINITY;

  for (const Player &target : players) {
    float dist2 = position.distance_squared_to(target.position);
    if (dist2 < best) {
      best = dist2;
      result = &target;
    }
  }

  return result;
}
const Vector3 *XtalPickupSim::_get_nearest_spider(const Vector3 &position) {
  const Vector3 *result = nullptr;
  float best = INFINITY;

  for (const Vector3 &target : spiders) {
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

int XtalPickupSim::absorb(Vector3 pos, float radius) {
  int result = 0;

  float radius2 = radius * radius;

  std::vector<SpatialHash::NodeID> ids;

  spatial_hash.lookup_area(ids, pos);

  std::sort(ids.begin(), ids.end(), std::greater<SpatialHash::NodeID>());

  for (auto id : ids)
    if (pos.distance_squared_to(spatial_hash.position[id]) < radius2) {
      result++;
      erase(id);
    }

  return result;
}

void XtalPickupSim::_physics_process(double delta) {
  if (physics_frame % 10 == 0) {
    _get_players(players, get_tree());
    _get_spiders(spiders, get_tree());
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

  static const float damping = 1.0 * damp_fac;

  static const float idle_height = 0.25;

  std::vector<SpatialHash::NodeID> nearby;

  if (spiders.empty()) {
    for (size_t i = 0; i < xtal_count; i++) {
      const Vector3 &position = spatial_hash.position[i];
      XtalState &xtal = xtals[i];

      Vector3 centroid = spatial_hash.dir_to_centroid(i);
      if (!centroid.is_zero_approx())
        xtal.velocity -= delta * centroid / centroid.length_squared() * 10.0;

      const Player *target_p = _get_nearest_player(position);

      if (target_p) {
        const Player &target = *target_p;

        Vector3 idle_pos = position;
        idle_pos.y = idle_height;

        Vector3 target_pos = idle_pos.lerp(target.position, target.force);

        Vector3 direction = (target_pos - position).normalized();

        Vector3 acceleration = 20.0 * direction - xtal.velocity;

        xtal.velocity += acceleration * delta * 2.0;
      }

      Vector3 new_pos = position + delta * xtal.velocity;

      if (new_pos.y < idle_height) {
        new_pos.y = idle_height;
        if (xtal.velocity.y < 0)
          xtal.velocity.y = 0;
      }

      spatial_hash.insert(i, new_pos);

      mm->set_instance_transform(mm_count++,
                                 Transform3D{xtal.rotation, position});
    }
  } else {
    for (size_t i = 0; i < xtal_count; i++) {
      const Vector3 &position = spatial_hash.position[i];
      XtalState &xtal = xtals[i];

      const Vector3 *target_p = _get_nearest_spider(position);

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

void XtalPickupPlayer::_ready() { add_to_group("xtal_players"); }
void XtalPickupSpider::_ready() { add_to_group("xtal_spiders"); }

void XtalPickupSim::_bind_methods() {
  ClassDB::bind_method(D_METHOD("insert", "transform"), &XtalPickupSim::insert);
  ClassDB::bind_method(D_METHOD("erase", "id"), &XtalPickupSim::erase);
  ClassDB::bind_method(D_METHOD("absorb", "position", "radius"),
                       &XtalPickupSim::absorb);
}

void XtalPickupPlayer::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_attract_force", "f"),
                       &XtalPickupPlayer::set_attract_force);
  ClassDB::bind_method(D_METHOD("get_attract_force"),
                       &XtalPickupPlayer::get_attract_force);
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "attract_force"),
               "set_attract_force", "get_attract_force");

  ClassDB::bind_method(D_METHOD("set_xtals", "x"),
                       &XtalPickupPlayer::set_xtals);
  ClassDB::bind_method(D_METHOD("get_xtals"), &XtalPickupPlayer::get_xtals);
  ADD_PROPERTY(PropertyInfo(Variant::INT, "xtals"), "set_xtals", "get_xtals");
}

void XtalPickupSpider::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_xtals", "x"),
                       &XtalPickupSpider::set_xtals);
  ClassDB::bind_method(D_METHOD("get_xtals"), &XtalPickupSpider::get_xtals);
  ADD_PROPERTY(PropertyInfo(Variant::INT, "xtals"), "set_xtals", "get_xtals");
}
