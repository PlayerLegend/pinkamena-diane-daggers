class_name ConfettiParticles
extends GPUParticles3D

var time: float = 0.0
@export var decal_canvas: DecalCanvas

var fps_time: float = 0.0
func _get_max_fall_time(
		fall_speed: float = 0.3,
		max_rise: float = 1.0
	) -> float:
	return (max_rise + global_position.y) / fall_speed
	
func _deferred_setup():
	fps_time = time + 1.0
	var cam = get_viewport().get_camera_3d()
	
	var dist = (cam.global_position - global_position).length()
	
	var fac = clamp((dist - 2.0) / 10.0, 0, 1.0)
	
	fixed_fps = lerp(20, 5,fac)
	
	lifetime = _get_max_fall_time() + 0.5
	
	print("Fixed fps ", fixed_fps, " lifetime ", lifetime, " fac ", clamp(global_position.y / 5, 0,1))

func _ready():
	_deferred_setup.call_deferred()

func _physics_process(delta: float) -> void:
	
	if time + 0.5 > lifetime:
		decal_canvas.add_effect(self)
	time += delta
