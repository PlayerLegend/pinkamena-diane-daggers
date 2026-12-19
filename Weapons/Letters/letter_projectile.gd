class_name LetterProjectile
extends LineProjectile
@onready var mesh_instance_3d: MeshInstance3D = $MeshInstance3D
@export var projectile_material: Material
@export var splatter_scene: PackedScene
#@export var boid_sim: BoidSim
@export var boid_flock: BoidFlockSpatialHash
@export var spiderling_sim: SpiderlingSim

var mesh: Mesh:
	set(value):
		mesh_instance_3d.mesh = value
		if mesh_instance_3d.mesh and projectile_material:
			mesh_instance_3d.set_surface_override_material(0, projectile_material)
	get():
		return mesh_instance_3d.mesh
		
func _ready() -> void:
	add_to_group("avoid_targets")
	mesh = mesh
	assert(boid_flock)

func _projectile_move(delta: float) -> ProjectileHit:
	var hit = super(delta)
	
	assert(spiderling_sim)
	
	if not boid_flock:
		push_warning("Boidsim not set in projectile")
		queue_free()
		return null
	
	var displacement = position - position_last
	
	if spiderling_sim.raycast_attack(position, displacement):
		print("HIT SPIDERLING")
		return ProjectileHit.new(self, self.position, displacement, -displacement.normalized())
	
	
	#var boid: int = boid_sim.raycast(position_last, position - position_last)
	
	if boid_flock.attack(position_last, position, 1):
		queue_free()
		return null
	else:
		return hit
