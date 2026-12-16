#include "SpatialHashPlaneNode3D.hpp"
#include <cassert>
#include <stack>

using namespace godot;

SpatialHashPlaneNode3D::NodeID
SpatialHashPlaneNode3D::get_id(Node *node) const {
  if (!node)
    return NODE_NULL;
  auto pair = instance_to_id.find(node->get_instance_id());

  if (pair == instance_to_id.end())
    return NODE_NULL;
  return pair->second;
}

std::array<SpatialHashPlaneNode3D::NodeID, 4>
SpatialHashPlaneNode3D::lookup_area(Vector3 pos) const {

  const Basis &basis = get_transform().basis;
  const Vector3 offset =
      -(basis.get_column(0) + basis.get_column(2)) * node_size;

  Vector2i coords = get_cell_coords(pos + offset);

  std::array<NodeID, 4> heads;

  int n = 0;
  for (int32_t dy = 0; dy <= 1; dy++)
    for (int32_t dx = 0; dx <= 1; dx++)
      heads[n++] = a_cells[get_cell_index(coords.x + dx, coords.y + dy)];

  return heads;
}

void SpatialHashPlaneNode3D::lookup_area(std::vector<NodeID> &dest,
                                         Vector3 pos) const {
  dest.resize(0);

  std::array<NodeID, 4> heads = lookup_area(pos);

  for (NodeID node : heads) {
    while (node < MAX_NODES) {

      if (pos.distance_squared_to(a_positions[node]) < node_size_squared)
        dest.push_back(node);

      node = next(node);
    }
  }
}

void SpatialHashPlaneNode3D::unlink(NodeID id) {
  assert(id < MAX_NODES);
  NodeLink &link = a_links[id];

  if (link.prev < MAX_NODES)
    a_links[link.prev].next = link.next;

  if (link.next < MAX_NODES)
    a_links[link.next].prev = link.prev;

  if (link.cell_index != NodeLink::CELL_NULL) {
    NodeID &cell = a_cells[link.cell_index];
    if (cell == id)
      cell = link.next;
  }

  link.next = NODE_NULL;
  link.prev = NODE_NULL;
  link.cell_index = NodeLink::CELL_NULL;
}

void SpatialHashPlaneNode3D::erase(NodeID id) {
  unlink(id);
  a_links[id].next = free_list;
  free_list = id;
  instance_to_id.erase(id_to_instance[id]);
  id_to_instance[id] = 0;
}

SpatialHashPlaneNode3D::NodeID SpatialHashPlaneNode3D::alloc_id() {
  if (free_list < MAX_NODES) {
    NodeID result = free_list;
    free_list = a_links[free_list].next;
    a_links[result].next = NODE_NULL;
    return result;
  } else {
    return NODE_NULL;
  }
}

void SpatialHashPlaneNode3D::insert_id(NodeID node, const Vector3 &pos) {
  assert(node < MAX_NODES);

  a_positions[node] = pos;

  Vector2i coords = get_cell_coords(pos);

  CellIndex cell_index = get_cell_index(coords.x, coords.y);

  NodeLink &link = a_links[node];

  if (link.cell_index == cell_index)
    return;

  unlink(node);
  NodeID &cell = a_cells[cell_index];

  if (cell < MAX_NODES)
    a_links[cell].prev = node;

  link.next = cell;
  link.cell_index = cell_index;
  cell = node;
}

void SpatialHashPlaneNode3D::insert(Node3D *node_ptr) {
  if (!node_ptr)
    return;

  NodeInstance instance = node_ptr->get_instance_id();

  auto pair = instance_to_id.find(instance);

  if (pair != instance_to_id.end()) {
    insert_id(pair->second, node_ptr->get_global_position());
    return;
  }

  NodeID id = alloc_id();

  if (id < MAX_NODES) {
    instance_to_id[instance] = id;
    id_to_instance[id] = instance;
    insert_id(id, node_ptr->get_global_position());
  } else {

    UtilityFunctions::push_error("Spatial hash is full.");
  }
}

Vector3 SpatialHashPlaneNode3D::dir_to_centroid(Node3D *node_ptr) const {
  if (!node_ptr)
    return Vector3{};

  Vector3 position = node_ptr->get_global_position();

  static std::vector<NodeID> ids;

  NodeID node_id = get_id(node_ptr);

  lookup_area(ids, position);

  size_t count = 0;
  Vector3 sum = Vector3{};

  for (NodeID id : ids) {
    if (id == node_id)
      continue;

    sum += a_positions[id];
    count++;
  }

  if (!count)
    return Vector3{};

  return (sum / (double)count) - position;
}

void SpatialHashPlaneNode3D::_physics_process(double) {
  std::stack<NodeID> bad_ids;

  for (const auto &pair : instance_to_id) {
    NodeInstance instance = pair.first;
    NodeID id = pair.second;

    Object *object = UtilityFunctions::instance_from_id(instance);

    if (!object) {
      bad_ids.push(id);
      continue;
    }

    Node3D *node_ptr = Object::cast_to<Node3D>(object);

    if (!node_ptr) {
      UtilityFunctions::push_error("Node became something else in "
                                   "SpatialHashPlaneNode3D, shouldn't happen.");
      bad_ids.push(id);
      continue;
    }

    insert_id(id, node_ptr->get_global_position());
  }

  while (!bad_ids.empty()) {
    erase(bad_ids.top());
    bad_ids.pop();
  }
}

SpatialHashPlaneNode3D::SpatialHashPlaneNode3D() {
  a_cells.fill(NODE_NULL);
  id_to_instance.fill(0);
  free_list = 0;
  for (size_t i = MAX_NODES - 2; i < MAX_NODES; i--) {
    a_links[i].next = i + 1;
  }
}

void SpatialHashPlaneNode3D::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_node_size", "s"),
                       &SpatialHashPlaneNode3D::set_node_size);
  ClassDB::bind_method(D_METHOD("get_node_size"),
                       &SpatialHashPlaneNode3D::get_node_size);
  ClassDB::bind_method(D_METHOD("insert", "node"),
                       &SpatialHashPlaneNode3D::insert);
  ClassDB::bind_method(D_METHOD("dir_to_centroid", "node"),
                       &SpatialHashPlaneNode3D::dir_to_centroid);

  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "node_size"), "set_node_size",
               "get_node_size");
}
