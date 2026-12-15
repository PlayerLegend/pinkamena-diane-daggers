extends Node3D
@onready var spiderling_sim: SpiderlingSim = $SpiderlingSim
@onready var mesh_instance_3d: MeshInstance3D = $MeshInstance3D

func _ready():
	spiderling_sim.create_spiderling(Vector3.ZERO)
	spiderling_sim.create_spiderling(Vector3.ZERO)
	spiderling_sim.create_spiderling(Vector3.ZERO)
	spiderling_sim.create_spiderling(Vector3.ZERO)
	spiderling_sim.create_spiderling(Vector3.ZERO)
	mesh_instance_3d.add_to_group("chase_targets")
