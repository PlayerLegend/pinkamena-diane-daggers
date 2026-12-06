extends MultiplayerSpawner
@export var boid_sim: BoidSim
@export var spider_egg_spatial_hash: SpatialHashPlane
@export var squid1_mmi: MMITracker
@export var xtal_mmi: MMITracker

func _ready():
    assert(boid_sim)
    assert(spider_egg_spatial_hash)
    child_entered_tree.connect(_on_child_entered_tree)

func _on_child_entered_tree(node: Node) -> void:
    if node is Squid:
        node.boid_sim = boid_sim
        if node is Squid1:
            node.set_mmi.call_deferred(squid1_mmi, xtal_mmi)
    elif node is SpiderEgg:
        node.spatial_hash = spider_egg_spatial_hash
