class_name ConfettiParticles
extends GPUParticles3D

var time: float = 0.0
@export var decal_canvas: DecalCanvas

func _physics_process(delta: float) -> void:
	if time + 0.5 > lifetime:
		decal_canvas.add_effect(self)
	time += delta
