extends MultiplayerSpawner
@export var boid_sim: BoidSim
@export var spider_egg_spatial_hash: SpatialHashPlane
@export var mmi_tracker: MMITracker
@export var arena: GameArena

func _ready():
    assert(boid_sim)
    assert(spider_egg_spatial_hash)
    assert(arena)
    child_entered_tree.connect(_on_child_entered_tree)

func _place_actor_outside(node: Node3D):
    var dir = Vector3(0,0,-1) * Quaternion(Vector3(0,1,0), randf_range(0, 2 * PI))
    
    
    #print("Set position ", node.teleport.origin)
    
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
    mmi_tracker.track_recursive.call_deferred(node)
    if node is Squid:
        node.boid_sim = boid_sim
        _place_actor_outside(node)
    elif node is Spider:
        _place_actor_outside(node)
    elif node is SpiderEgg:
        node.spatial_hash = spider_egg_spatial_hash
