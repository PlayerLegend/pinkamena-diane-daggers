#include "BoidMMI.hpp"
#include <godot_cpp/variant/typed_array.hpp>

using namespace godot;

void BoidMMI::set_types(TypedArray<BoidType> boid_types) {
  // Tear down anything from a previous call.
  TypedArray<Node> old_children = get_children();
  for (int i = 0; i < old_children.size(); i++) {
    if (MultiMeshInstance3D *mmi =
            Object::cast_to<MultiMeshInstance3D>(old_children[i])) {
      remove_child(mmi);
      mmi->queue_free();
    }
  }
  multimeshes.clear();

  for (int i = 0; i < boid_types.size(); i++) {
    Ref<BoidType> type = boid_types[i];

    if (!type.is_valid())
      continue;

    Ref<MultiMesh> mm;
    mm.instantiate();
    mm->set_transform_format(MultiMesh::TRANSFORM_3D);
    mm->set_use_colors(false);
    mm->set_use_custom_data(true);
    mm->set_mesh(type->get_mesh());
    // Allocate once; visible_instance_count controls how many are drawn.
    mm->set_instance_count(MAX_BOIDS);
    mm->set_visible_instance_count(0);

    MultiMeshInstance3D *mmi = memnew(MultiMeshInstance3D);
    mmi->set_multimesh(mm);
    if (type->get_material_override().is_valid())
      mmi->set_material_override(type->get_material_override());

    add_child(mmi);
    multimeshes.push_back(MMIRef{mm});
  }
}

void BoidMMI::finish_frame() {
  for (auto &ref : multimeshes) {
    ref.multimesh->set_visible_instance_count(ref.count);
    ref.count = 0;
  }
}

void BoidMMI::set_transform(uint8_t type, float flash,
                            const Transform3D &transform) {

  if (type < multimeshes.size()) {
    Ref<MultiMesh> mm = multimeshes[type].multimesh;
    size_t i = multimeshes[type].count++;
    mm->set_instance_transform(i, transform);
    mm->set_instance_custom_data(i, Color(flash, 0, 0, 0));
  }
}

void BoidMMI::clear() {
  for (auto &ref : multimeshes) {
    ref.multimesh->set_visible_instance_count(0);
    ref.count = 0;
  }
}
