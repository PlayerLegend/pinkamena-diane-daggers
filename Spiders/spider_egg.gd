class_name SpiderEgg
extends StaticBody3D

#@export var spiderling_scene: PackedScene
@export var colors: Array[Color]
@export var height: float = 2.5
@export var velocity: Vector3
@export var lifetime: float = 10.0
@export var keepout: Area3D
@export var spatial_hash: SpatialHashPlane:
	set(value):
		spatial_hash = value
		if spatial_hash:
			spatial_hash.insert(self)
			
@onready var mesh_instance_3d: MeshInstance3D = $MeshInstance3D

signal spider_egg_finished(egg: SpiderEgg)

var _position_oscillator: DampedOscillatorVector3

func _ready():
	mesh_instance_3d.set_instance_shader_parameter("color", colors.pick_random())
	mesh_instance_3d.set_instance_shader_parameter("flash_start", randf_range(0,1))

func _physics_avoid(delta: float):
	if not spatial_hash:
		return
		
	var direction := spatial_hash.dir_to_centroid(self)
	if not direction.is_zero_approx():
		_position_oscillator.velocity -= delta * direction / direction.length_squared()
	
func _process(delta: float):
	rotation.y += delta
	#
#func _spawn_spiderling():
	#var spiderling: Spiderling = spiderling_scene.instantiate()
	#get_parent().add_child(spiderling)
	#spiderling.position = position
	
func _physics_process(delta: float) -> void:
	
	if not _position_oscillator:
		_position_oscillator = DampedOscillatorVector3.new(15, 0.15)
		_position_oscillator.position = position
		_position_oscillator.velocity = velocity
	
	_position_oscillator.position = position
	_position_oscillator.target = Vector3(
		position.x,
		height,
		position.z,
	)
	_position_oscillator.delta = delta
	position = _position_oscillator.position
	
	lifetime -= delta
	
	if lifetime <= 0:
		spider_egg_finished.emit(self)
		#for i in range(5):
			#_spawn_spiderling()
		queue_free()
		
	_physics_avoid(delta)
