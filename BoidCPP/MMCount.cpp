#include "MultiMeshCount.hpp"

using namespace godot;

void MultiMeshCount::push(Transform3D t, Color custom) {

  if (should_grow) {

    should_grow = false;

    if (count >= alloc) {

      if (count > 10000) {
        static bool did_warn = false;
        if (!did_warn)
          UtilityFunctions::push_warning("Excessive count in MultiMeshCount");
        did_warn = true;
        return;
      }

      alloc = count + 10;
      set_instance_count(alloc);

      count = 0;
      set_visible_instance_count(0);

      UtilityFunctions::print("MM alloc ", alloc);
    }
  }

  if (count < alloc) {
    set_instance_transform(count, t);
    set_instance_custom_data(count, custom);
    set_visible_instance_count(count + 1);
  }

  count++;
}

void MultiMeshCount::end_frame() {

  set_visible_instance_count(Math::min(count, alloc));

  if (count >= alloc)
    should_grow = true;
  else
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

  alloc = 1;
  count = 0;
  should_grow = false;
}

void MultiMeshCount::_bind_methods() {
  ClassDB::bind_method(D_METHOD("push", "transform", "custom"),
                       &MultiMeshCount::push);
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

    mm->end_frame();
    return;
  }

  case NOTIFICATION_READY:

    set_process(true);
    set_process_priority(999);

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

    if (is_visible_in_tree())
      multimesh->push(get_global_transform(), custom);

    return;

  case NOTIFICATION_READY:
    set_process(true);

    if (get_process_priority() < 1)
      set_process_priority(1);
    return;
  }
}

void MultiMeshUser3D::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_multimesh", "multimesh"),
                       &MultiMeshUser3D::set_multimesh);
  ClassDB::bind_method(D_METHOD("get_multimesh"),
                       &MultiMeshUser3D::get_multimesh);

  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "multimesh",
                            PROPERTY_HINT_RESOURCE_TYPE, "MultiMeshCount"),
               "set_multimesh", "get_multimesh");

  ClassDB::bind_method(D_METHOD("set_custom", "custom"),
                       &MultiMeshUser3D::set_custom);
  ClassDB::bind_method(D_METHOD("get_custom"), &MultiMeshUser3D::get_custom);

  ADD_PROPERTY(PropertyInfo(Variant::COLOR, "custom"), "set_custom",
               "get_custom");
}

void MultiMeshCountInstance3D::_bind_methods() {}
