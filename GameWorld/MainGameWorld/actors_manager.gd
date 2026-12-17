extends MultiplayerSpawner
@export var boid_sim: BoidSim
@export var spider_egg_spatial_hash: SpatialHashPlaneNode3D
@export var mmi_tracker: MMITracker
@export var arena: GameArena
@export var spiderling_sim: SpiderlingSim
@export var decal_canvas: DecalCanvas
@export var afterimage_material: Material

@export var egg_finished_sound: AudioStream

@onready var death_sound: AudioStreamPlayer3D = $"../DeathSound"

func _on_spider_egg_finished(egg: SpiderEgg):
	decal_canvas.add_splatter(egg.position, randf_range(2,3))
	if egg.health > 0:
		for i in range(5):
			spiderling_sim.create_spiderling(egg.position)

	var afterimage := Afterimage.new()
	add_child(afterimage)
	afterimage.transform = egg.transform
	afterimage.scale = Vector3.ONE * 1.2
	afterimage.mesh = egg.mesh_instance_3d.mesh
	afterimage.material_override = afterimage_material
	
	death_sound.position = egg.position
	death_sound.stream = egg_finished_sound
	death_sound.play()
	
func _ready():
	assert(boid_sim)
	assert(spider_egg_spatial_hash)
	assert(arena)
	assert(spiderling_sim)
	child_entered_tree.connect(_on_child_entered_tree)

func _place_actor_outside(node: Node3D):
	var dir = Vector3(0,0,-1) * Quaternion(Vector3(0,1,0), randf_range(0, 2 * PI))
	
	if node is Squid:
		node.set_path(
			-dir * arena.enemy_spawn_radius,
			dir * arena.enemy_edge_radius
		)
	else:
		node.teleport = Transform3D(
			Basis.looking_at(dir),
			-dir * arena.enemy_spawn_radius
		)

func _on_child_entered_tree(node: Node) -> void:
	#mmi_tracker.track_recursive.call_deferred(node)
	if node is Squid:
		node.boid_sim = boid_sim
		_place_actor_outside(node)
	elif node is Spider:
		_place_actor_outside(node)
	elif node is SpiderEgg:
		node.spatial_hash = spider_egg_spatial_hash
		node.spider_egg_finished.connect(_on_spider_egg_finished)
