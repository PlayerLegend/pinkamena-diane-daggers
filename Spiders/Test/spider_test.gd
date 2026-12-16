extends Node3D

var cooldown: float
@export var spider: Spider
@export var spider_egg_spatial_hash: SpatialHashPlaneNode3D
@onready var xtal_spawn: Marker3D = $XtalSpawn
@onready var mmi_tracker: MMITracker = $MMITracker
@onready var xtal_pickup_sim: XtalPickupSim = $XtalPickupSim

func _physics_process(delta: float) -> void:
	if cooldown < 0:
		xtal_pickup_sim.insert(xtal_spawn.global_transform)
		cooldown = 0.1
	else:
		cooldown -= delta

func _on_child_entered_tree(node):
	if node is SpiderEgg:
		node.spatial_hash = spider_egg_spatial_hash

func _ready():
	NetworkTime.start()
	child_entered_tree.connect(_on_child_entered_tree)
