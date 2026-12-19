#include "BoidSpatialHash.hpp"
#include "Physics.hpp"

using namespace godot;

void BoidFlockSpatialHash::resize(size_t n) {
  a_position.resize(n);
  a_velocity.resize(n);
  a_avoid_dir.resize(n);
  a_type.resize(n);
  spatial_hash.resize(n);
}

bool BoidFlockSpatialHash::add_type(Ref<BoidType> boid_type, size_t count) {

  if (boid_type->id < 0)
    return false;

  if (type_id_map.size() < boid_type->id)
    type_id_map.resize(boid_type->id + 1);

  size_t begin = size();

  resize(begin + count);

  for (size_t i = begin, max = size(); i < max; i++)
    a_type[i] = boid_type->id;

  size_t index = type_array.size();

  type_array.push_back({*this, begin, count, boid_type});

  type_id_map[boid_type->id] = index;

  return true;
}

void BoidFlockSpatialHash::node_queue_free(NodeID node) {

  Type *type = get_node_type(node);

  type->queue_free(node - type->begin);
}

bool BoidFlockSpatialHash::attack(Vector3 begin, Vector3 end, int amount) {
  static std::vector<NodeID> ids;

  spatial_hash.walk(ids, begin, end);

  real_t best = INFINITY;

  NodeID hit = NODE_NULL;

  for (NodeID id : ids) {

    if (end.distance_squared_to(a_position[id]) <
        BOID_NEIGHBOR_RADIUS_SQUARED) {
      Vector3 new_dir = a_position[id] - end;
      Vector3 &old_dir = a_avoid_dir[id];

      if (old_dir.is_zero_approx() ||
          new_dir.length_squared() < old_dir.length_squared())
        old_dir = new_dir;
    }

    Type *type = get_node_type(id);

    real_t dist = segment_sphere_intersect(begin, end, a_position[id],
                                           type->type->radius_collision);

    if (dist < best) {
      best = dist;
      hit = id;
    }
  }

  if (hit == NODE_NULL)
    return false;

  Type *type = get_node_type(hit);

  type->queue_damage(hit - type->begin, amount);

  return true;
}

void BoidFlockSpatialHash::find_radius(std::vector<NodeID> &dest,
                                       const Vector3 &pos, float radius) {
  dest.clear();

  static std::vector<NodeID> ids;

  lookup_area(ids, pos);

  for (NodeID id : ids) {
    Type *type = get_node_type(id);

    if (!type)
      continue;

    float r = radius + type->type->radius_collision;
    float r2 = r * r;

    if (pos.distance_squared_to(a_position[id]) < r2)
      dest.push_back(id);
  }
}

bool BoidFlockSpatialHash::is_hit(const Vector3 &point, float radius) {

  static std::vector<NodeID> ids;

  find_radius(ids, point, radius);

  return !ids.empty();
}

void BoidFlockSpatialHash::free_radius(const Vector3 &pos, float radius) {
  static std::vector<NodeID> ids;

  find_radius(ids, pos, radius);

  for (NodeID id : ids)
    node_queue_free(id);
}

// Type

BoidFlockSpatialHash::NodeID
BoidFlockSpatialHash::Type::alloc(const Vector3 &pos, const Vector3 &vel) {
  if (!is_full()) {
    NodeID result = allocated++;
    insert(result, pos);
    State state = get_state(result);
    state.velocity = vel;
    state.avoid = Vector3{};
    return result;
  } else
    return NODE_NULL;
}

void BoidFlockSpatialHash::Type::insert(NodeID id, const Vector3 &pos) {

  if (!is_valid(id))
    return;

  spatial_hash.insert(id + begin, pos);
}

BoidFlockSpatialHash::Type::State
BoidFlockSpatialHash::Type::get_state(NodeID id) {

  static Vector3 dummy;

  if (!is_valid(id))
    return State{dummy, dummy, dummy};

  id += begin;

  return State{spatial_hash.a_position[id], spatial_hash.a_velocity[id],
               spatial_hash.a_avoid_dir[id]};
}

BoidFlockSpatialHash::Type::Sums
BoidFlockSpatialHash::Type::get_sums(NodeID id) {
  if (!is_valid(id))
    return Sums{};

  id += begin;

  static std::vector<NodeID> ids;

  spatial_hash.lookup_area(ids, spatial_hash.a_position[id]);

  Vector3 sum_velocity;
  Vector3 sum_position;

  size_t count = 0;

  Vector3 position = spatial_hash.a_position[id];

  for (auto other : ids) {
    if (other == id)
      continue;

    if (spatial_hash.a_position[other].distance_squared_to(position) >
        BOID_NEIGHBOR_RADIUS_SQUARED)
      continue;

    count++;

    sum_velocity += spatial_hash.a_velocity[other];
    sum_position += spatial_hash.a_position[other];
  }

  if (!count)
    return Sums{};

  return Sums{
      sum_position / (double)count - position,
      sum_velocity / (double)count,
  };
}

void BoidFlockSpatialHash::Type::queue_free(NodeID node) {

  if (is_valid(node))
    to_free.insert(node);
}

void BoidFlockSpatialHash::Type::queue_damage(NodeID node, NodeID amount) {
  to_damage.push({node, amount});
}

void BoidFlockSpatialHash::Type::free(EraseMove move) {
  if (move.to != move.from) {
    spatial_hash.insert(move.to, spatial_hash.a_position[move.from]);
    spatial_hash.a_velocity[move.to] = spatial_hash.a_velocity[move.from];
    spatial_hash.a_avoid_dir[move.to] = spatial_hash.a_avoid_dir[move.from];
  }

  spatial_hash.unlink(move.from);

  allocated--;
}

BoidFlockSpatialHash::Type::EraseMove BoidFlockSpatialHash::Type::reap_node() {

  if (to_free.empty())
    return EraseMove{};

  NodeID id = *to_free.begin();

  EraseMove result{id, (NodeID)(allocated - 1)};

  EraseMove move{
      (NodeID)(begin + result.to),
      (NodeID)(begin + result.from),
  };

  free(move);
  to_free.erase(id);

  return result;
}

void BoidFlockSpatialHash::_bind_methods() {
  ClassDB::bind_method(D_METHOD("attack", "begin", "end", "amount"),
                       &BoidFlockSpatialHash::attack);
  ClassDB::bind_method(D_METHOD("is_hit", "point", "radius"),
                       &BoidFlockSpatialHash::is_hit);
  ClassDB::bind_method(D_METHOD("free_radius", "pos", "radius"),
                       &BoidFlockSpatialHash::free_radius);
}
