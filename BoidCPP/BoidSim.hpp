#pragma once

#include "BoidNearest.hpp"
#include "BoidSound.hpp"
#include "BoidState.hpp"
#include "BoidType.hpp"
#include "SpatialHash.hpp"
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace BoidSim {

static constexpr float BOID_NEIGHBOR_RADIUS = 3.0;
static constexpr float BOID_NEIGHBOR_RADIUS_SQUARED =
    BOID_NEIGHBOR_RADIUS * BOID_NEIGHBOR_RADIUS;
static constexpr float BOID_SEPARATION = 1.0;
static constexpr float BOID_SEPARATION_SQUARED =
    BOID_SEPARATION * BOID_SEPARATION;

static constexpr float BOID_AVOIDANCE_RADIUS = 3.0;
static constexpr float BOID_AVOIDANCE_RADIUS_SQUARED =
    BOID_AVOIDANCE_RADIUS * BOID_AVOIDANCE_RADIUS;

using NodeID = uint16_t;
static constexpr NodeID NODE_NULL = -1;

using TypeID = uint8_t;
static constexpr TypeID TYPE_MAX = -1;
using Vector3 = godot::Vector3;
using Quaternion = godot::Quaternion;

struct EraseMove {
  TypeID type;
  NodeID to = NODE_NULL;
  NodeID from = NODE_NULL;

  bool is_valid() { return to != NODE_NULL && from != NODE_NULL; }
};

class FlockArrays {
  using SpatialHash = godot::SpatialHash<NodeID, 32, 8, 32>;
  SpatialHash spatial_hash;

  std::vector<size_t> type_begin;

  size_t allocated = 0;

public:
  std::vector<Vector3> position;
  std::vector<Vector3> velocity;
  std::vector<Vector3> avoid_dir;

  FlockArrays() { spatial_hash.set_node_size_max(BOID_NEIGHBOR_RADIUS); }

  TypeID push_type(size_t size) {

    if (type_begin.size() == TYPE_MAX)
      return TYPE_MAX;

    TypeID result = type_begin.size();
    type_begin.push_back(allocated);
    allocated += size;

    position.resize(allocated);
    velocity.resize(allocated);
    avoid_dir.resize(allocated);

    return result;
  }

  bool type_is_valid(size_t t) const { return t < type_begin.size(); }

  bool node_is_valid(NodeID n) const { return n < allocated; }

  NodeID to_global(TypeID t, NodeID n) const {
    if (!type_is_valid(t))
      return NODE_NULL;

    n += type_begin[t];

    if (!node_is_valid(n))
      return NODE_NULL;

    return n;
  }

  bool erase(EraseMove m) {

    if (!type_is_valid(m.type))
      return false;

    size_t to = m.to + type_begin[m.type];
    size_t from = m.from + type_begin[m.type];

    if (!node_is_valid(to) || !node_is_valid(from))
      return false;

    if (to != from) {
      spatial_hash.insert(to, position[from]);
      position[to] = position[from];
      velocity[to] = velocity[from];
      avoid_dir[to] = avoid_dir[from];
    }

    spatial_hash.unlink(from);

    return true;
  }

  const Vector3 *get_positions(TypeID type) {
    if (!type_is_valid(type))
      return nullptr;
    return position.data() + type_begin[type];
  }

  const Vector3 &get_position(TypeID type, NodeID node) const {

    node = to_global(type, node);

    static Vector3 dummy;

    if (!node_is_valid(node))
      return dummy;

    return position[node];
  }

  struct ConstRef {
    const Vector3 &position;
    const Vector3 &velocity;
    const Vector3 &avoid;

    ConstRef(FlockArrays &f, TypeID type, NodeID node, NodeID global)
        : position(f.position[global]), velocity(f.velocity[global]),
          avoid(f.avoid_dir[global]) {}

  public:
    ConstRef(FlockArrays &f, TypeID type, NodeID node)
        : ConstRef(f, type, node, f.to_global(type, node)) {}
  };

  void get_nearby(std::vector<NodeID> &ids, const Vector3 &pos, float radius) {
    ids.clear();

    static std::vector<NodeID> ids_all;

    spatial_hash.lookup_area(ids_all, pos);

    float r2 = radius * radius;

    for (NodeID id : ids_all) {

      if (pos.distance_squared_to(position[id]) < r2)
        ids.push_back(id);
    }
  }

  void get_neighbors(std::vector<NodeID> &ids, NodeID node) {

    ids.clear();

    if (!node_is_valid(node))
      return;

    static std::vector<NodeID> ids_all;

    const Vector3 &pos = position[node];

    spatial_hash.lookup_area(ids_all, pos);

    for (NodeID id : ids_all) {
      if (id == node)
        continue;

      if (pos.distance_squared_to(position[id]) < BOID_NEIGHBOR_RADIUS_SQUARED)
        ids.push_back(id);
    }
  }
};

class TypeArrays {
  FlockArrays &flock;

  std::vector<Vector3> steering;
  std::vector<Quaternion> rotation;
  std::vector<float> flash;
  std::vector<uint8_t> health;

public:
  const size_t size;
  const TypeID type;

  TypeArrays(FlockArrays &f, size_t s)
      : flock(f), size(s), type(f.push_type(size)) {
    steering.resize(s);
    rotation.resize(s);
    flash.resize(s);
    health.resize(s);
  }

  void erase(EraseMove m) {
    steering[m.to] = steering[m.from];
    rotation[m.to] = rotation[m.from];
    flash[m.to] = flash[m.from];
    health[m.to] = health[m.from];
  }

  const Vector3 &get_position(NodeID node) const {
    return flock.get_position(type, node);
  }

  const Vector3 *get_positions() const { return flock.get_positions(type); }

  struct FlockConstRef : public FlockArrays::ConstRef {
    FlockConstRef(const TypeArrays &a, NodeID node)
        : ConstRef(a.flock, a.type, node) {}
  };

  void set_steering(NodeID node, const Vector3 &val) { steering[node] = val; }

  struct LocalSums {
    Vector3 dir_to_centroid = Vector3{};
    Vector3 velocity = Vector3{};

    LocalSums(const TypeArrays &t, NodeID node) {
      std::vector<NodeID> ids;

      node = t.flock.to_global(t.type, node);

      t.flock.get_neighbors(ids, node);

      if (ids.empty())
        return;

      Vector3 position_sum = Vector3{};
      Vector3 velocity_sum = Vector3{};

      for (NodeID id : ids) {
        position_sum += t.flock.position[id];
        velocity_sum += t.flock.velocity[id];
      }

      dir_to_centroid =
          position_sum / (float)ids.size() - t.flock.position[node];

      velocity = velocity_sum / (float)ids.size();
    }
  };
};

class PhysicsInterpolation {

  std::vector<Vector3> position;
  std::vector<Quaternion> rotation;

public:
  PhysicsInterpolation(size_t s) {
    position.resize(s);
    rotation.resize(s);
  }

  void erase(EraseMove m) {
    position[m.to] = position[m.from];
    rotation[m.to] = rotation[m.from];
  }
};

class ProcessedGate {

  std::vector<bool> processed;
  bool state = true;

public:
  ProcessedGate(size_t s) { processed.resize(s); }
  void erase(EraseMove m) { processed[m.to] = processed[m.from]; }
  bool is_processed(NodeID node) { return processed[node] == state; }
  void set_processed(NodeID node) { processed[node] = state; }
  void clear() { state = !state; }
};

class Physics {
  FlockArrays &arrays;

  bool attack(Vector3 begin, Vector3 end, int amount);
  bool is_hit(const Vector3 &point, float radius);
  bool free_radius(const Vector3 &pos, float radius);
  Physics(FlockArrays &a) : arrays(a) {}
};

class Allocator {
  const TypeID type;
  const size_t max = 0;
  size_t allocated = 0;

public:
  using ReapSet = std::set<NodeID, std::greater<NodeID>>;

private:
  ReapSet to_free;

public:
  size_t size() const { return allocated; }

  bool is_valid(NodeID node) const { return node < allocated; }

  void queue_free(NodeID node) {
    if (is_valid(node))
      to_free.insert(node);
  }

  EraseMove reap() {
    if (to_free.empty())
      return EraseMove{};

    NodeID node = *to_free.begin();

    to_free.erase(node);

    if (!is_valid(node))
      return EraseMove{};

    allocated--;

    return EraseMove{type, node, (NodeID)allocated};
  }

  Allocator(const TypeArrays &a) : type(a.type), max(a.size) {}
};

class Reaper {
  godot::Node *parent;
  Allocator &allocator;
  FlockArrays &flock;
  TypeArrays &type_arrays;
  PhysicsInterpolation &physics_interpolation;
  ProcessedGate &processed;

  void signal();

public:
  Reaper(godot::Node *p, Allocator &alloc, FlockArrays &f, TypeArrays &t,
         PhysicsInterpolation &phys, ProcessedGate &proc)
      : parent(p), allocator(alloc), flock(f), type_arrays(t),
        physics_interpolation(phys), processed(proc) {}

  void reap() {
    signal();

    while (true) {
      EraseMove move = allocator.reap();
      if (!move.is_valid())
        return;

      if (!flock.erase(move))
        return;

      type_arrays.erase(move);
      physics_interpolation.erase(move);
      processed.erase(move);
    }
  }
};

class ChaseTargets {
  using Camera3D = godot::Camera3D;
  using Node = godot::Node;
  Node *parent;

  static const Camera3D *find_camera(Node *node) {
    if (!node)
      return nullptr;

    if (Camera3D *cam = godot::Object::cast_to<Camera3D>(node))
      return cam;

    for (int i = 0; i < node->get_child_count(); i++)
      if (const Camera3D *cam = find_camera(node->get_child(i)))
        return cam;

    return nullptr;
  }

  static Vector3 get_camera_forward(Node *p_node) {
    const godot::Camera3D *cam = find_camera(p_node);
    if (!cam)
      return Vector3{};

    return -cam->get_global_transform().basis.get_column(2);
  }

public:
  std::vector<Vector3> position;
  std::vector<Vector3> direction;

  void update() {
    position.clear();
    direction.clear();

    for (auto node : parent->get_tree()->get_nodes_in_group("chase_targets")) {
      godot::Node3D *node_3d = godot::Object::cast_to<godot::Node3D>(node);

      if (node_3d) {
        position.push_back(node_3d->get_global_position());
        direction.push_back(get_camera_forward(node_3d));
      }
    }
  }

  const Vector3 *get_position(size_t i) const {
    if (i < position.size())
      return &position[i];
    return nullptr;
  }

  const Vector3 *get_direction(size_t i) const {
    if (i < direction.size())
      return &direction[i];
    return nullptr;
  }

  ChaseTargets(godot::Node *p) : parent(p) {}
};

class Priority {
  const TypeArrays &arrays;
  const Allocator &allocator;
  const ChaseTargets &targets;
  nearest::NodeNearestGroup<NodeID, 16> nearest;
  size_t nearest_target = 0;

public:
  void insert(NodeID node) {
    const Vector3 *near =
        nearest.insert(targets.position, node, arrays.get_position(node));

    if (near)
      nearest_target = near - targets.position.data();
    else
      nearest_target = -1;
  }

  void refresh() {
    nearest.refresh(targets.position, arrays.get_positions(), allocator.size());
  }

  Priority(const TypeArrays &arr, const Allocator &alloc, const ChaseTargets &t)
      : arrays(arr), allocator(alloc), targets(t) {}

  size_t size() { return nearest.size(); }
  NodeID get_node(size_t i) const { return nearest.get_node(i); }

  size_t get_nearest_target() const { return nearest_target; }
};

class ProcessQueue {
  size_t iterator = 0;
  static constexpr size_t general_limit = 200;
  size_t priority_completed = 0;
  size_t general_completed = 0;

  ProcessedGate &processed_gate;

  TypeArrays &arrays;
  Allocator &allocator;
  Priority priority;

public:
  ProcessQueue(TypeArrays &arr, Allocator &alloc, ProcessedGate &proc,
               const ChaseTargets &targets)
      : arrays(arr), allocator(alloc), processed_gate(proc),
        priority(arr, alloc, targets) {}

  void start_frame() {
    priority.refresh();
    priority_completed = 0;
    general_completed = 0;
  }

  NodeID next() {
    NodeID node = NODE_NULL;

    if (priority_completed < priority.size()) {
      node = priority.get_node(priority_completed++);
    }

    else {
      size_t limit = godot::Math::min<size_t>(allocator.size(), general_limit);
      while (true) {
        if (general_completed >= limit)
          return NODE_NULL;

        node = iterator % allocator.size();

        if (node == 0)
          processed_gate.clear();

        general_completed++;
        iterator++;

        if (!processed_gate.is_processed(node))
          break;
      }
    }

    processed_gate.set_processed(node);

    if (allocator.is_valid(node)) {
      priority.insert(node);
      return node;
    }

    else
      return NODE_NULL;
  }
  size_t get_nearest_target() const { return priority.get_nearest_target(); }
};

Vector3 compute_steering(const TypeArrays &arrays, const BoidType &type,
                         const Vector3 *target_pos, const Vector3 *target_dir,
                         NodeID node);

class Sound {
  godot::Node *parent;
  const TypeArrays &arrays;
  Allocator &allocator;
  node_sound::NodeSound<NodeID, 4> sound;

public:
  void start_frame() {
    godot::Camera3D *camera = parent->get_viewport()->get_camera_3d();

    if (!camera)
      return;

    sound.set_position(camera->get_global_position());
  }

  void insert(NodeID node) { sound.insert(node, arrays.get_position(node)); }

  void finish_frame() {
    sound.move_players(arrays.get_positions(), allocator.size());
  }

  Sound(const TypeArrays &arr, Allocator &alloc, godot::Node *p)
      : arrays(arr), allocator(alloc), sound(p) {}
};

class BoidProcessSlow {
  BoidType &type;
  TypeArrays &arrays;
  ProcessQueue queue;
  Sound &sound;
  ChaseTargets &targets;

  const Allocator &allocator;

public:
  BoidProcessSlow(BoidType &t, TypeArrays &arr, Allocator &alloc,
                  ProcessedGate &proc, Sound &s, ChaseTargets &targ)
      : type(t), arrays(arr), queue(arr, alloc, proc, targ), sound(s),
        allocator(alloc), targets(targ) {}

  void tick() {

    while (true) {
      NodeID node = queue.next();

      if (!allocator.is_valid(node))
        break;

      sound.insert(node);

      size_t nearest = queue.get_nearest_target();

      arrays.set_steering(
          node, compute_steering(arrays, type, targets.get_position(nearest),
                                 targets.get_direction(nearest), node));
    }
  }
};

class BoidSimType {
  BoidType &type;
  TypeArrays arrays;
  PhysicsInterpolation physics_interpolation;
  ProcessedGate processed_gate;
  Allocator allocator;
  Reaper reaper;
  ChaseTargets targets;
  Sound sound;
  BoidProcessSlow slow;

public:
  BoidSimType(godot::Node *parent, BoidType &t, FlockArrays &flock)
      : type(t), arrays(flock, t.max_count), physics_interpolation(t.max_count),
        processed_gate(t.max_count), allocator(arrays),
        reaper(parent, allocator, flock, arrays, physics_interpolation,
               processed_gate),
        targets(parent), sound(arrays, allocator, parent),
        slow(t, arrays, allocator, processed_gate, sound, targets) {}

  void physics_tick() {

    reaper.reap();

    sound.start_frame();

    targets.update();

    slow.tick();

    sound.finish_frame();
  }
};

class BoidSim : public godot::Node {
  GDCLASS(BoidSim, godot::Node)

  FlockArrays flock;

public:
  void _notification(int p_what);

  // types

  godot::TypedArray<BoidType> types;

  void set_types(godot::TypedArray<BoidType> val) { types = val; }
  const godot::TypedArray<BoidType> &get_types() { return types; }

  // boid lifetime

  int insert(int type, godot::Transform3D, Vector3 velocity, int health);

  void erase(int boid);

  void clear();

  // state

  godot::Ref<BoidState> get_state(int);

  void set_state(int, godot::Ref<BoidState>);

  // sim lifetime

  BoidSim();

  ~BoidSim();

protected:
  static void _bind_methods();
};

}; // namespace BoidSim

namespace godot {} // namespace godot
