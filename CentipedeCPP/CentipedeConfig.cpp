#include "CentipedeConfig.hpp"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void CentipedeConfig::_bind_methods() {
  // count
  ClassDB::bind_method(D_METHOD("set_count", "count"),
                       &CentipedeConfig::set_count);
  ClassDB::bind_method(D_METHOD("get_count"), &CentipedeConfig::get_count);
  ADD_PROPERTY(PropertyInfo(Variant::INT, "count"), "set_count", "get_count");

  // mesh
  ClassDB::bind_method(D_METHOD("set_mesh", "mesh"),
                       &CentipedeConfig::set_mesh);
  ClassDB::bind_method(D_METHOD("get_mesh"), &CentipedeConfig::get_mesh);
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "mesh",
                            PROPERTY_HINT_RESOURCE_TYPE, "Mesh"),
               "set_mesh", "get_mesh");

  // material
  ClassDB::bind_method(D_METHOD("set_material", "material"),
                       &CentipedeConfig::set_material);
  ClassDB::bind_method(D_METHOD("get_material"),
                       &CentipedeConfig::get_material);
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "material",
                            PROPERTY_HINT_RESOURCE_TYPE, "Material"),
               "set_material", "get_material");

  // scene
  ClassDB::bind_method(D_METHOD("set_scene", "scene"),
                       &CentipedeConfig::set_scene);
  ClassDB::bind_method(D_METHOD("get_scene"), &CentipedeConfig::get_scene);
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "scene",
                            PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"),
               "set_scene", "get_scene");
}
