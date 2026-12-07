#include "TrackMMI.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <stack>

using namespace godot;

void MMITracker::track(MMITarget *target) {
  if (!target)
    return;

  UtilityFunctions::print("Tracking MMI target");

  instances.push_back(target->get_instance_id());
}

void MMITracker::set_meshes(const TypedArray<MultiMesh> &val) {
  meshes = val;

  if (get_process_priority() < 1)
    set_process_priority(1);

  mesh_mmi.clear();

  for (Ref<MultiMesh> mm : meshes) {
    if (!mm.is_valid())
      continue;

    mm->set_instance_count(0);
    mm->set_transform_format(MultiMesh::TRANSFORM_3D);
    mm->set_use_custom_data(true);
    mm->set_use_colors(false);

    mesh_mmi.emplace_back(this, mm);
  }
}

void MMITracker::_process(double) {

  if (Engine::get_singleton()->is_editor_hint())
    return;

  size_t mesh_count = meshes.size();

  if (mesh_mmi.size() != mesh_count)
    return;

  for (MeshMMI &mmi : mesh_mmi) {
    if (!mmi.mm.is_valid()) {
      UtilityFunctions::push_error("Broken MultiMesh reference");
      continue;
    }

    if (mmi.visible > mmi.allocated) {
      mmi.mm->set_instance_count(mmi.visible);
      mmi.allocated = mmi.visible;
    }
  }

  for (MeshMMI &mmi : mesh_mmi)
    mmi.visible = 0;

  for (int i = 0; i < instances.size(); i++) {
    Instance instance = instances[i];
    Object *object = UtilityFunctions::instance_from_id(instance);
    MMITarget *target = Object::cast_to<MMITarget>(object);

    if (!target) {
      size_t top = instances.size() - 1;
      instances[i] = instances[top];
      instances.resize(top);
      i--;
      continue;
    }

    if (target->mm_index < 0 || target->mm_index >= mesh_count) {
      UtilityFunctions::push_error("Bad index on MMITarget ", target->mm_index);
      continue;
    }

    if (!target->is_visible_in_tree())
      continue;

    MeshMMI &mmi = mesh_mmi[target->mm_index];

    if (mmi.visible < mmi.allocated) {
      Ref<MultiMesh> mm = meshes[target->mm_index];

      if (mm.is_valid()) {
        mm->set_instance_transform(mmi.visible, target->get_global_transform());
        mm->set_instance_custom_data(mmi.visible, target->mm_custom);
      }
    }

    mmi.visible++;
  }

  int i = 0;
  for (MeshMMI &mmi : mesh_mmi) {
    if (mmi.mm.is_valid()) {

      mmi.mm->set_visible_instance_count(
          Math::min<uint16_t>(mmi.visible, mmi.allocated));

      UtilityFunctions::print("Set visible instance count ",
                              Math::min<uint16_t>(mmi.visible, mmi.allocated),
                              " on ", i);
    }
    i++;
  }
}

void MMITracker::track_recursive(Node *node) {
  std::stack<Node *> nodes;

  nodes.push(node);

  while (!nodes.empty()) {
    node = nodes.top();

    nodes.pop();

    if (!node)
      continue;

    MMITarget *mmi_target = Object::cast_to<MMITarget>(node);

    if (mmi_target)
      track(mmi_target);

    for (auto child_v : node->get_children())
      nodes.push(Object::cast_to<Node>(child_v));
  }
}

void MMITarget::_bind_methods() {
  ClassDB::bind_method(D_METHOD("get_mm_custom"), &MMITarget::get_mm_custom);
  ClassDB::bind_method(D_METHOD("set_mm_custom", "val"),
                       &MMITarget::set_mm_custom);
  ADD_PROPERTY(PropertyInfo(Variant::COLOR, "mm_custom"), "set_mm_custom",
               "get_mm_custom");

  ClassDB::bind_method(D_METHOD("get_mm_index"), &MMITarget::get_mm_index);
  ClassDB::bind_method(D_METHOD("set_mm_index", "val"),
                       &MMITarget::set_mm_index);
  ADD_PROPERTY(PropertyInfo(Variant::INT, "mm_index"), "set_mm_index",
               "get_mm_index");
}

void MMITracker::_bind_methods() {
  ClassDB::bind_method(D_METHOD("get_meshes"), &MMITracker::get_meshes);
  ClassDB::bind_method(D_METHOD("set_meshes", "val"), &MMITracker::set_meshes);
  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "meshes", PROPERTY_HINT_TYPE_STRING,
                            String::num(Variant::OBJECT) + "/" +
                                String::num(PROPERTY_HINT_RESOURCE_TYPE) +
                                ":MultiMesh"),
               "set_meshes", "get_meshes");

  ClassDB::bind_method(D_METHOD("track", "target"), &MMITracker::track);
  ClassDB::bind_method(D_METHOD("track_recursive", "target"),
                       &MMITracker::track_recursive);
}
