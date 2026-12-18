#include "Centipede.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>

using namespace godot;

static Node *instantiate_global_class(const StringName &name) {
  TypedArray<Dictionary> list =
      ProjectSettings::get_singleton()->get_global_class_list();
  for (int i = 0; i < list.size(); i++) {
    Dictionary d = list[i];
    if (StringName(d["class"]) == name) {
      Ref<Script> s = ResourceLoader::get_singleton()->load(d["path"]);
      if (s.is_null())
        return nullptr;
      Variant v = s->call("new");
      return Object::cast_to<Node>(v.operator Object *());
    }
  }
  return nullptr;
}

void CentipedeBase::advance(const Transform3D &xform) {
  Vector3 last = path[head_index].position;
  Vector3 to_head = xform.origin - last;
  double dist = to_head.length();

  interp_fac = dist / segment_spacing;

  Quaternion rotation = xform.basis.get_rotation_quaternion();

  while (dist >= segment_spacing) {
    last += (to_head / dist) * segment_spacing;
    head_index = path.wrap(head_index - 1);
    PathNode &target = path[head_index];
    target.position = last;
    target.rotation = rotation;
    to_head = xform.origin - last;
    dist = to_head.length();
  }

  animation_time +=
      (xform.origin - animation_lastpos).length() / animation_distance;
  animation_lastpos = xform.origin;
  animation_time = animation_time - std::floor(animation_time);
}

void Centipede::_notification(int p_what) {
  if (Engine::get_singleton()->is_editor_hint()) {
    return;
  }

  switch (p_what) {

  case NOTIFICATION_PROCESS: {

    path.advance(get_global_transform());

    advance_targets();
    advance_children();
    return;
  }

  case NOTIFICATION_READY:

    if (Engine::get_singleton()->is_editor_hint())
      return;

    setup_config();

    set_process(true);

    set_as_top_level(true);

    setup_arrays();

    return;
  }
}

void Centipede::setup_config() {
  size_t existing_children_count = 0;

  for (auto child_node : get_children()) {
    Node3D *child = Object::cast_to<Node3D>(child_node);
    if (!child)
      continue;

    segment_multimeshes.push_back(nullptr);
    existing_children_count++;
  }

  for (const auto &row_v : config) {
    CentipedeConfig *config = Object::cast_to<CentipedeConfig>(row_v);

    if (!config) {
      UtilityFunctions::push_error("Bad type in CentipedeConfig array");
      continue;
    }

    for (auto child : get_children())
      segment_multimeshes.push_back(nullptr);

    for (size_t i = 0, max = config->count; i < max; i++) {
      Node *new_node = config->scene->instantiate();
      Node3D *node3d = Object::cast_to<Node3D>(new_node);
      if (!node3d) {
        UtilityFunctions::push_error("Non Node3D in centipede config");
        memfree(new_node);
        continue;
      }
      add_child(new_node);
      segment_multimeshes.push_back(config->mesh);
    }
  }

  int process_priority = get_process_priority() + 1;

  size_t count = 0;

  for (auto child_node : get_children()) {
    Node3D *child = Object::cast_to<Node3D>(child_node);
    if (!child)
      continue;

    child->set_as_top_level(true);

    if (child->get_process_priority() < process_priority)
      child->set_process_priority(process_priority);

    count++;
  }

  path.initialize(count, get_global_transform());
}

void Centipede::set_children_visuals() {

  size_t i = 0;

  bool did_set_head = false;

  for (auto mm : segment_multimeshes) {

    if (!did_set_head) {
      did_set_head = true;
      if (mm.is_valid())
        mm->push(get_global_transform(), Color{});
    } else {
      if (mm.is_valid()) {
        mm->push(path.get_segment_transform(i),
                 Color{(float)get_animation_time(i), 0, 0, 0});
      }

      i++;
    }
  }
}

void Centipede::advance_children() {
  bool did_set_head = false;

  size_t i = 0;

  for (auto child_node : get_children()) {

    Node3D *child = Object::cast_to<Node3D>(child_node);

    if (!child)
      continue;

    Ref<MultiMeshCount> mm;

    if (!did_set_head) {
      did_set_head = true;
      child->set_global_transform(get_global_transform());
    } else {
      child->set_global_transform(path.get_segment_transform(i));

      i++;
    }
  }
}

void Centipede::_bind_methods() { // segment_spacing
  ClassDB::bind_method(D_METHOD("set_segment_spacing", "spacing"),
                       &Centipede::set_segment_spacing);
  ClassDB::bind_method(D_METHOD("get_segment_spacing"),
                       &Centipede::get_segment_spacing);
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "segment_spacing",
                            PROPERTY_HINT_RANGE,
                            "0.001,100.0,0.001,or_greater"),
               "set_segment_spacing", "get_segment_spacing");

  ClassDB::bind_method(D_METHOD("get_animation_time", "segment_index"),
                       &Centipede::get_animation_time);

  ClassDB::bind_method(D_METHOD("set_config", "config"),
                       &Centipede::set_config);
  ClassDB::bind_method(D_METHOD("get_config"), &Centipede::get_config);
  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "config", PROPERTY_HINT_TYPE_STRING,
                            String::num(Variant::OBJECT) + "/" +
                                String::num(PROPERTY_HINT_RESOURCE_TYPE) +
                                ":CentipedeConfig"),
               "set_config", "get_config");
}
