#include "TrackMMI.hpp"
#include <godot_cpp/classes/multi_mesh.hpp>

using namespace godot;

void MMITracker::track(MMITarget *target) {
  if (!target)
    return;

  instances.push_back(target->get_instance_id());
}

void MMITracker::_process(double) {

  Ref<MultiMesh> mm = get_multimesh();

  if (!mm.is_valid())
    return;

  if (!did_init) {
    did_init = true;
    mm->set_instance_count(0);
    mm->set_transform_format(MultiMesh::TRANSFORM_3D);
    mm->set_use_custom_data(true);
    mm->set_use_colors(false);
    if (get_process_priority() < 1)
      set_process_priority(1);
  }

  if (mm->get_instance_count() < instances.size())
    mm->set_instance_count(instances.size());

  for (int i = 0; i < instances.size();) {
    Instance instance = instances[i];
    Object *object = UtilityFunctions::instance_from_id(instance);
    MMITarget *target = Object::cast_to<MMITarget>(object);

    if (!target) {
      size_t top = instances.size() - 1;
      instances[i] = instances[top];
      instances.resize(top);
      continue;
    }

    mm->set_instance_transform(i, target->get_global_transform());
    mm->set_instance_custom_data(i, target->mmi_custom);

    i++;
  }

  mm->set_visible_instance_count(instances.size());
}

void MMITarget::_bind_methods() {
  ClassDB::bind_method(D_METHOD("get_mmi_custom"), &MMITarget::get_mmi_custom);
  ClassDB::bind_method(D_METHOD("set_mmi_custom", "val"),
                       &MMITarget::set_mmi_custom);

  ADD_PROPERTY(PropertyInfo(Variant::COLOR, "mmi_custom"), "set_mmi_custom",
               "get_mmi_custom");
}

void MMITracker::_bind_methods() {
  ClassDB::bind_method(D_METHOD("track", "target"), &MMITracker::track);
}
