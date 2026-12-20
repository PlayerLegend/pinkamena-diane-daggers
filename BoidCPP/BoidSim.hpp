#pragma once

#include "BoidNearest.hpp"
#include "BoidSound.hpp"
#include "BoidState.hpp"
#include "BoidType.hpp"
#include "Physics.hpp"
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
  TypeID type = -1;
  NodeID to = NODE_NULL;
  NodeID from = NODE_NULL;

  bool is_valid() { return to != NODE_NULL && from != NODE_NULL; }

  EraseMove offset(NodeID offs) {
    return EraseMove{type, (NodeID)(to + offs), (NodeID)(from + offs)};
  }

  template <typename T> void apply(std::vector<T> &array) {
    if (to < array.size() && from < array.size())
      array[to] = array[from];
  }
};

struct DamageEvent {
  NodeID node;
  uint8_t amount;
};

class Allocator;
class Health;

class FlockArrays {
  using SpatialHash = godot::SpatialHash<NodeID, 32, 8, 32>;
  SpatialHash flock_neighbors;
  SpatialHash flock_collision;

  size_t allocated = 0;

  struct Type {
    Allocator &allocator;
    Health &health;
    size_t begin;
    float collision_radius;
  };

  std::vector<Type> types;

  std::vector<uint8_t> node_type;

public:
  std::vector<Vector3> position;
  std::vector<Vector3> velocity;
  std::vector<Vector3> avoid_dir;

  void set_max_collision_radius(float val) {
    flock_collision.set_node_size_max(val);
  }

  FlockArrays() {
    flock_neighbors.set_node_size_max(BOID_NEIGHBOR_RADIUS);
    flock_collision.set_node_size_max(BOID_NEIGHBOR_RADIUS);
  }

  int raycast(const Vector3 &begin, const Vector3 &end);
  int attack(const Vector3 &begin, const Vector3 &end, uint8_t damage);
  bool is_hit(const Vector3 &point, float radius);
  void free_radius(const Vector3 &pos, float radius);

  TypeID push_type(Allocator &a, Health &h, size_t size,
                   float collision_radius) {

    if (allocated + size >= (NodeID)(-1))
      return TYPE_MAX;

    if (types.size() == TYPE_MAX)
      return TYPE_MAX;

    TypeID result = types.size();
    types.push_back({a, h, allocated, collision_radius});
    size_t begin = allocated;
    allocated += size;

    position.resize(allocated);
    velocity.resize(allocated);
    avoid_dir.resize(allocated);
    node_type.resize(allocated);
    flock_neighbors.resize(allocated);
    flock_collision.resize(allocated);

    for (size_t i = begin; i < allocated; i++) {
      node_type[i] = result;
    }

    return result;
  }

  bool type_is_valid(size_t t) const { return t < types.size(); }

  bool node_is_valid(size_t n) const { return n < allocated; }

  NodeID to_global(size_t t, size_t n) const {
    if (!type_is_valid(t))
      return NODE_NULL;

    size_t g = n + types[t].begin;

    if (!node_is_valid(g))
      return NODE_NULL;

    if (node_type[g] != t)
      return NODE_NULL;

    return g;
  }

  NodeID get_type(NodeID n) const {
    if (!node_is_valid(n))
      return TYPE_MAX;

    return node_type[n];
  }

  NodeID to_local(NodeID node) const {
    TypeID t = get_type(node);

    if (type_is_valid(t))
      return node - types[t].begin;

    return NODE_NULL;
  }

  void erase(EraseMove m) {

    if (!type_is_valid(m.type))
      return;

    m = m.offset(types[m.type].begin);

    if (!node_is_valid(m.to) || !node_is_valid(m.from))
      return;

    if (m.to != m.from) {
      flock_neighbors.insert(m.to, position[m.from]);
      flock_collision.insert(m.to, position[m.from]);
      m.apply(position);
      m.apply(velocity);
      m.apply(avoid_dir);
    }

    flock_neighbors.unlink(m.from);
    flock_collision.unlink(m.from);
  }

  const Vector3 *get_positions(TypeID type) {
    if (!type_is_valid(type))
      return nullptr;
    return position.data() + types[type].begin;
  }

  const Vector3 &get_position(TypeID type, NodeID node) const {

    node = to_global(type, node);

    static Vector3 dummy;

    if (!node_is_valid(node))
      return dummy;

    return position[node];
  }

  const Vector3 &get_velocity(TypeID type, NodeID node) const {

    node = to_global(type, node);

    static Vector3 dummy;

    if (!node_is_valid(node))
      return dummy;

    return velocity[node];
  }

  void set_velocity(TypeID type, NodeID node, const Vector3 &v) {

    node = to_global(type, node);

    if (node_is_valid(node))
      velocity[node] = v;
  }

  void set_avoid_dir(TypeID type, NodeID node, const Vector3 &d) {

    node = to_global(type, node);

    if (node_is_valid(node))
      avoid_dir[node] = d;
  }

  void set_position(TypeID type, NodeID node, const Vector3 &p) {

    node = to_global(type, node);

    if (node_is_valid(node)) {
      position[node] = p;
      flock_neighbors.insert(node, p);
      flock_collision.insert(node, p);
    }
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

    flock_neighbors.lookup_area(ids_all, pos);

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

    flock_neighbors.lookup_area(ids_all, pos);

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

public:
  const size_t size;
  const TypeID type;

  TypeArrays(FlockArrays &f, Allocator &a, Health &h, size_t s,
             float collision_radius)
      : flock(f), size(s), type(f.push_type(a, h, size, collision_radius)) {
    steering.resize(s);
    rotation.resize(s);
  }

  bool is_valid() const { return type != TYPE_MAX; }

  void erase(EraseMove m) {
    m.apply(steering);
    m.apply(rotation);
  }

  const Vector3 &get_position(NodeID node) const {
    return flock.get_position(type, node);
  }

  void set_position(NodeID node, const Vector3 &p) {
    flock.set_position(type, node, p);
  }

  const Vector3 &get_velocity(NodeID node) const {
    return flock.get_velocity(type, node);
  }

  void set_velocity(NodeID node, const Vector3 &v) {
    flock.set_velocity(type, node, v);
  }

  void set_avoid_dir(NodeID node, const Vector3 &d) {
    flock.set_avoid_dir(type, node, d);
  }

  const Vector3 *get_positions() const { return flock.get_positions(type); }

  const Quaternion &get_rotation(NodeID node) const { return rotation[node]; }
  void set_rotation(NodeID node, const Quaternion &r) { rotation[node] = r; }

  struct FlockConstRef : public FlockArrays::ConstRef {
    FlockConstRef(const TypeArrays &a, NodeID node)
        : ConstRef(a.flock, a.type, node) {}
  };

  void set_steering(NodeID node, const Vector3 &val) { steering[node] = val; }
  const Vector3 &get_steering(NodeID node) { return steering[node]; }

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
  TypeArrays &arrays;

  std::vector<Vector3> position;
  std::vector<Quaternion> rotation;

  float physics_delta = 1.0;
  float frame_time = 1.0;

public:
  PhysicsInterpolation(TypeArrays &arr) : arrays(arr) {
    position.resize(arr.size);
    rotation.resize(arr.size);
  }

  void erase(EraseMove m) {
    m.apply(position);
    m.apply(rotation);
  }

  void set_node(NodeID node) {
    position[node] = arrays.get_position(node);
    rotation[node] = arrays.get_rotation(node);
  }

  void set_physics_delta(float delta) {
    physics_delta = delta;
    frame_time = 0;
  }

  void accumulate_frame_time(float delta) {
    frame_time = godot::Math::min(frame_time + delta, physics_delta);
  }

  godot::Transform3D get_transform(NodeID node) const {
    float frac = frame_time / physics_delta;

    Vector3 result_pos = position[node].lerp(arrays.get_position(node), frac);
    Quaternion result_rot =
        rotation[node].slerp(arrays.get_rotation(node), frac);

    return godot::Transform3D{result_rot, result_pos};
  }
};

class ProcessedGate {

  std::vector<bool> processed;
  bool state = false;

public:
  ProcessedGate(size_t s) { processed.resize(s); }
  void erase(EraseMove m) { m.apply(processed); }
  bool is_processed(NodeID node) { return processed[node] == state; }
  void set_processed(NodeID node) { processed[node] = state; }
  void clear() { state = !state; }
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

  bool is_full() { return allocated >= max; }

  NodeID allocate() {
    if (!is_full())
      return allocated++;
    return NODE_NULL;
  }

  Allocator(const TypeArrays &a) : type(a.type), max(a.size) {}
};

class Health {
  Allocator &allocator;
  std::vector<uint8_t> health;
  std::vector<bool> flash;

public:
  void clear_flash(NodeID node) { flash[node] = false; }

  void take_damage(NodeID node, uint8_t amount) {

    if (!allocator.is_valid(node))
      return;

    uint8_t &dest = health[node];

    if (dest <= amount) {
      dest = 0;
      allocator.queue_free(node);
    } else {
      dest -= amount;
    }

    flash[node] = true;
  }

  void erase(EraseMove m) {
    m.apply(health);
    m.apply(flash);
  }

  uint8_t get_health(NodeID node) { return health[node]; }
  void set_health(NodeID node, uint8_t h) { health[node] = h; }

  bool get_flash(NodeID node) { return flash[node]; }

  Health(Allocator &alloc, size_t s) : allocator(alloc) {
    health.resize(s);
    flash.resize(s);
  };
};

class StateManager {

  godot::Ref<BoidType> boid_type_ref;

  TypeArrays &arrays;
  Health &health;

public:
  StateManager(godot::Ref<BoidType> btr, TypeArrays &arr, Health &h)
      : boid_type_ref(btr), arrays(arr), health(h) {}

  godot::Ref<BoidState> get_state(NodeID node) {

    godot::Ref<BoidState> result = memnew(BoidState);

    result->type = boid_type_ref;
    result->health = health.get_health(node);
    result->transform = godot::Transform3D(arrays.get_rotation(node),
                                           arrays.get_position(node));
    result->velocity = arrays.get_velocity(node);
    result->flash = health.get_flash(node);

    return result;
  }

  void set_state(NodeID node, godot::Ref<BoidState> state) {
    if (!state.is_valid())
      return;
  }
};

class Reaper {
  godot::Node *parent;
  Allocator &allocator;
  FlockArrays &flock;
  TypeArrays &type_arrays;
  PhysicsInterpolation &physics_interpolation;
  ProcessedGate &processed;
  Health &health;
  StateManager &state_manager;

public:
  Reaper(godot::Node *p, Allocator &alloc, FlockArrays &f, TypeArrays &t,
         PhysicsInterpolation &phys, ProcessedGate &proc, Health &h,
         StateManager &s)
      : parent(p), allocator(alloc), flock(f), type_arrays(t),
        physics_interpolation(phys), processed(proc), health(h),
        state_manager(s) {}

  void reap() {

    while (true) {
      EraseMove move = allocator.reap();

      if (!move.is_valid())
        return;

      godot::Ref<BoidState> state = state_manager.get_state(move.to);

      parent->emit_signal("boid_removed", state);

      flock.erase(move);
      type_arrays.erase(move);
      physics_interpolation.erase(move);
      processed.erase(move);
      health.erase(move);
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

    if (allocator.is_valid(node)) {

      processed_gate.set_processed(node);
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

  void set_stream(godot::Ref<godot::AudioStream> val) { sound.set_stream(val); }

  Sound(const TypeArrays &arr, Allocator &alloc, godot::Node *p)
      : parent(p), arrays(arr), allocator(alloc), sound(p) {}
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

    queue.start_frame();

    while (true) {
      NodeID node = queue.next();

      if (!allocator.is_valid(node))
        break;

      sound.insert(node);

      size_t nearest = queue.get_nearest_target();

      arrays.set_steering(
          node, compute_steering(arrays, type, targets.get_position(nearest),
                                 targets.get_direction(nearest), node));

      arrays.set_avoid_dir(node, Vector3{});
    }
  }
};

class BoidSimType {
  BoidType &type;
  godot::Ref<BoidType> boid_type_ref;
  TypeArrays arrays;
  PhysicsInterpolation physics_interpolation;
  ProcessedGate processed_gate;
  Allocator allocator;
  Health health;
  StateManager state_manager;
  Reaper reaper;
  ChaseTargets targets;
  Sound sound;
  BoidProcessSlow slow;

public:
  BoidSimType(godot::Node *parent, godot::Ref<BoidType> type_ref,
              FlockArrays &flock)
      : type(**type_ref), boid_type_ref(type_ref),
        arrays(flock, allocator, health, type.max_count, type.radius_collision),
        physics_interpolation(arrays), processed_gate(type.max_count),
        allocator(arrays), health(allocator, type.max_count),
        state_manager(type_ref, arrays, health),
        reaper(parent, allocator, flock, arrays, physics_interpolation,
               processed_gate, health, state_manager),
        targets(parent), sound(arrays, allocator, parent),
        slow(type, arrays, allocator, processed_gate, sound, targets) {
    sound.set_stream(type.idle_sound);
  }

  void queue_free(NodeID node) { allocator.queue_free(node); }

  bool is_valid() const { return arrays.is_valid(); }

  void physics_frame(double delta);

  void graphics_frame(double delta);

  void clear() {
    for (size_t i = 0, max = allocator.size(); i < max; i++)
      allocator.queue_free(i);

    reaper.reap();
  }

  NodeID insert(godot::Transform3D xform, Vector3 velocity, int health);

  godot::Ref<BoidState> get_state(NodeID node) {
    if (!allocator.is_valid(node))
      return nullptr;

    return state_manager.get_state(node);
  }

  void set_state(NodeID node, godot::Ref<BoidState> state) {
    state_manager.set_state(node, state);
  }
};

class BoidSim : public godot::Node {
  GDCLASS(BoidSim, godot::Node)

  FlockArrays flock;

  std::vector<BoidSimType> types;

public:
  void _notification(int p_what);

  // types

  godot::TypedArray<BoidType> types_val;

  void set_types(godot::TypedArray<BoidType> val) { types_val = val; }
  godot::TypedArray<BoidType> get_types() { return types_val; }

  // physics

  bool attack(Vector3 begin, Vector3 end, int amount);

  bool is_hit(const Vector3 &point, float radius);

  void free_radius(const Vector3 &pos, float radius);

  // boid lifetime

  int insert(int type, godot::Transform3D, Vector3 velocity, int health);

  void erase(int boid);

  void clear();

  // state

  godot::Ref<BoidState> get_state(int);

  void set_state(int, godot::Ref<BoidState>);

  // sim lifetime

  BoidSim() {};

  ~BoidSim() {};

protected:
  static void _bind_methods();
};

}; // namespace BoidSim

namespace godot {} // namespace godot
