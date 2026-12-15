class_name AfterimageSpawner
extends Node3D

@export var spiderling_sim: SpiderlingSim

@export var boid_sim: BoidSim
#@onready var mesh_instance_3d: MeshInstance3D = $MeshInstance3D
@export var afterimage_material: StandardMaterial3D

func _on_spiderling_removed(state: SpiderlingState):
	var afterimage := Afterimage.new()
	add_child(afterimage)
	afterimage.transform = state.transform
	afterimage.scale = Vector3.ONE * 1.2
	afterimage.mesh = state.mesh
	afterimage.material_override = afterimage_material

func _on_boid_removed(
	state: BoidState
	):
	if state.health > 0:
		return
	var afterimage := Afterimage.new()
	add_child(afterimage)
	afterimage.transform = state.transform
	afterimage.scale = Vector3.ONE * 1.2
	afterimage.mesh = state.type.mesh
	afterimage.material_override = afterimage_material

func _on_projectile_hit(hit: ProjectileHit):
	var projectile = hit.projectile
	if projectile is LetterProjectile:
		var afterimage := Afterimage.new()
		add_child(afterimage)
		afterimage.global_transform = projectile.transform
		afterimage.mesh = projectile.mesh
		afterimage.material_override = afterimage_material

func add_projectile(projectile: Projectile):
	projectile.projectile_hit.connect(_on_projectile_hit)

func _ready():
	assert(boid_sim)
	boid_sim.boid_removed.connect(_on_boid_removed)
	spiderling_sim.spiderling_removed.connect(_on_spiderling_removed)
	
