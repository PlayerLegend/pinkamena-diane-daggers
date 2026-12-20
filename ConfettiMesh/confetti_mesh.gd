class_name ConfettiMesh
extends MultiMeshUser3D

@export var decal_canvas: DecalCanvas

@export var meshes: Array[MultiMeshCount]

var cutoff = -3.0
@onready var fall_speed = 1.0

var did_init: bool = false

func _ready():
	if did_init:
		return
		
	did_init = true
	
	fall_speed = randf_range(0.4,0.8)
	
	assert(meshes)
	
	multimesh = meshes.pick_random()
	
	custom.g = randf_range(-0.05, 0.05)
	custom.b = randf_range(0,1)
	custom.a = randf_range(0,1)
	rotation.y = randf_range(-PI, PI)

func _process(delta: float) -> void:
	custom.r = min(custom.r + delta, 1.0)
	position.y -= delta * fall_speed;
	if position.y < cutoff:
		decal_canvas.add_effect(self)
