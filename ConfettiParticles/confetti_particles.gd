extends GPUParticles3D

var time: float = 0.0

func _physics_process(delta: float) -> void:
	if time > lifetime:
		queue_free()
	time += delta
