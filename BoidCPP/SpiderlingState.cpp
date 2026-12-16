#include "SpiderlingState.hpp"

using namespace godot;

#define PROP(N, ...)                                                           \
  ClassDB::bind_method(D_METHOD("set_" #N, "value"),                           \
                       &SpiderlingState::set_##N);                             \
  ClassDB::bind_method(D_METHOD("get_" #N), &SpiderlingState::get_##N);        \
  ADD_PROPERTY(PropertyInfo(__VA_ARGS__), "set_" #N, "get_" #N);

void SpiderlingState::_bind_methods() {
  PROP(health, Variant::INT, "health")
  PROP(velocity, Variant::VECTOR3, "velocity")
  PROP(transform, Variant::TRANSFORM3D, "transform")
  PROP(mesh, Variant::OBJECT, "mesh", PROPERTY_HINT_RESOURCE_TYPE, "Mesh")
}
