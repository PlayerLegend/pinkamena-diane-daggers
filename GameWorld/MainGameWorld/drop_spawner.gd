extends Node3D

@export var static_mesh_manager: StaticMeshManager
@export var decal_canvas: DecalCanvas
@export var gib_scenes: Array[PackedScene]
@export var boid_sim: BoidSim
@export var xtal_pickup_scene: PackedScene
@export var confetti_scene: PackedScene
@export var xtal_pickup_sim: XtalPickupSim

@onready var death_sound: AudioStreamPlayer3D = $DeathSound

var gib_sims: Array[GibSim]

func _ready():
	assert(boid_sim)
	boid_sim.boid_removed.connect(_on_boid_removed)
	
	for child in get_children():
		if child is GibSim:
			gib_sims.push_back(child)

func throw_gib(pos: Vector3, vel: Vector3):
	var sim = gib_sims.pick_random()
	
	sim.create_gib(pos, vel + Vector3(randf_range(-1,1), randf_range(0,1), randf_range(-1,1)))

func _on_boid_removed(
	state: BoidState
):
	print("Got boid removed signal in drop spawner")
	var randvel = Vector3(
		randf_range(-1,1),
		randf_range(0,1),
		randf_range(-1,1)
	) * state.velocity.length()
	
	for i in range(state.type.gib_count):
		throw_gib(state.transform.origin, state.velocity + Vector3.UP * 2.0 + randvel)
		
	if state.type.drops_xtal:
		xtal_pickup_sim.insert(state.transform)
		
	death_sound.position = state.transform.origin
	death_sound.play()
	death_sound.pitch_scale = 1.0 + randf_range(-0.05, 0.05)
	
	#var confetti: ConfettiParticles = confetti_scene.instantiate()
	#add_child(confetti)
	#confetti.position = state.transform.origin
	#confetti.amount = 5 * state.type.health
	#confetti.decal_canvas = decal_canvas

	var confetti: ConfettiMesh = confetti_scene.instantiate()
	add_child(confetti)
	confetti.position = state.transform.origin
	confetti.rotation.y = randf_range(-PI, PI)
	#confetti.amount = 5 * state.type.health
	confetti.decal_canvas = decal_canvas
