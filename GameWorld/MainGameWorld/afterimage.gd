class_name Afterimage
extends MeshInstance3D

var lifetime: float = 1.0 / 20.0
var time: float = 0
@export var lifetime_scale: float = 1.5

func _process(delta: float):
	var fac = time / lifetime
	fac = fac / (lifetime / 2 + fac)
	scale = Vector3.ONE * lerp(0.0, lifetime_scale, fac)
	#scale = Vector3.ONE * lifetime_scale
	time += delta
	if time > lifetime:
		queue_free()
	
