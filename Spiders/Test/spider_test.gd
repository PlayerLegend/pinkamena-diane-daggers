extends Node3D

var cooldown: float
@export var spider_1: Spider1
@export var spider_egg_spatial_hash: SpatialHashPlane

func _physics_process(delta: float) -> void:
    if cooldown < 0:
        spider_1.launch_egg()
        cooldown = 1.0
    else:
        cooldown -= delta

func _on_child_entered_tree(node):
    if node is SpiderEgg:
        node.spatial_hash = spider_egg_spatial_hash

func _ready():
    child_entered_tree.connect(_on_child_entered_tree)
