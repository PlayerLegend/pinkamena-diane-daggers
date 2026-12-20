class_name ConfettiMesh
extends MultiMeshUser3D

@export var decal_canvas: DecalCanvas

var cutoff = -3.0

func _process(delta: float) -> void:
	custom.r = min(custom.r + delta, 1.0)
	position.y -= delta * 0.3;
	if position.y < cutoff:
		decal_canvas.add_effect(self)
