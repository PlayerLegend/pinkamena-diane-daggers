class_name Afterimage
extends MeshInstance3D

var lifetime: float = 1.0 / 20.0

func _process(delta: float):
    if lifetime <= 0.0:
        queue_free()
    else:
        lifetime -= delta
