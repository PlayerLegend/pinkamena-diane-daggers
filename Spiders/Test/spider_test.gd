extends Node3D

var cooldown: float
@export var spider: Spider
@export var spider_egg_spatial_hash: SpatialHashPlane
@export var xtal_scene: PackedScene
@onready var xtal_spawn: Marker3D = $XtalSpawn
@onready var mmi_tracker: MMITracker = $MMITracker

func _physics_process(delta: float) -> void:
    if cooldown < 0:
        var xtal = xtal_scene.instantiate()
        add_child(xtal)
        xtal.transform = xtal_spawn.transform
        mmi_tracker.track_recursive(xtal)
        cooldown = 0.1
    else:
        cooldown -= delta

func _on_child_entered_tree(node):
    if node is SpiderEgg:
        node.spatial_hash = spider_egg_spatial_hash

func _ready():
    NetworkTime.start()
    child_entered_tree.connect(_on_child_entered_tree)
