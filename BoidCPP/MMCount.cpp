#include "TrackMMI.hpp"

using namespace godot;

void MultiMeshCount::push(Transform3D t, Color custom) {
  if (count < alloc) {
    set_instance_transform(count, t);
    set_instance_custom_data(count, custom);
  }
  count++;
}

void MultiMeshCount::begin_frame() {
  if (count >= alloc) {

    if (count > 10000) {
      UtilityFunctions::push_warning("Excessive count in MultiMeshCount");
      return;
    }

    alloc = count + 10;
    set_instance_count(alloc);

    UtilityFunctions::print("MM count ", count, " alloc ", alloc);
  }

  count = 0;
}

void MultiMeshCount::init() {
  set_instance_count(0);
  set_transform_format(MultiMesh::TRANSFORM_3D);
  set_use_custom_data(true);
  set_use_colors(false);

  set_instance_count(1);
  set_instance_transform(0, Transform3D{});
  set_visible_instance_count(1);
}

void MultiMeshCount::_bind_methods() {
  ClassDB::bind_method(D_METHOD("push", "transform", "custom"),
                       &MultiMeshCount::push);
  ClassDB::bind_method(D_METHOD("begin_frame"), &MultiMeshCount::push);
}

void MultiMeshCountInstance3D::_notification(int p_what) {
  if (Engine::get_singleton()->is_editor_hint()) {
    return;
  }

  switch (p_what) {

  case NOTIFICATION_PROCESS: {
    Ref<MultiMeshCount> mm = get_multimesh();

    if (!mm.is_valid()) {
      UtilityFunctions::push_warning("Invalid MultiMesh");
      return;
    }

    mm->begin_frame();
    return;
  }

  case NOTIFICATION_READY:

    set_process(true);

    Ref<MultiMeshCount> mm = get_multimesh();

    if (!mm.is_valid())
      return;

    mm->init();

    return;
  }
}

void MultiMeshUser3D::_notification(int p_what) {
  if (Engine::get_singleton()->is_editor_hint()) {
    return;
  }

  switch (p_what) {

  case NOTIFICATION_PROCESS:
    if (!multimesh.is_valid())
      return;

    multimesh->push(get_global_transform(), custom);
    return;

  case NOTIFICATION_READY:
    set_process(true);
    set_process_priority(999);
    return;
  }
}

void MultiMeshUser3D::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_multimesh", "multimesh"),
                       &MultiMeshUser3D::set_multimesh);
  ClassDB::bind_method(D_METHOD("get_multimesh"),
                       &MultiMeshUser3D::get_multimesh);

  ClassDB::bind_method(D_METHOD("set_custom", "custom"),
                       &MultiMeshUser3D::set_custom);
  ClassDB::bind_method(D_METHOD("get_custom"), &MultiMeshUser3D::get_custom);

  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "multimesh",
                            PROPERTY_HINT_RESOURCE_TYPE, "MultiMeshCount"),
               "set_multimesh", "get_multimesh");

  ADD_PROPERTY(PropertyInfo(Variant::COLOR, "custom"), "set_custom",
               "get_custom");
}

void MultiMeshCountInstance3D::_bind_methods() {}
