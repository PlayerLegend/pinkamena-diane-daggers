extends Node3D

@export var boid_sim: BoidSim
@export var afterimage_spawner: AfterimageSpawner

func _ready():
    assert(boid_sim)
    child_entered_tree.connect(_on_child_entered_tree)

func _on_child_entered_tree(node: Node):
    if node is Projectile:
        node.projectile_hit.connect(_on_projectile_hit)
        afterimage_spawner.add_projectile(node)
    if node is LetterProjectile:
        node.boid_sim = boid_sim

func _on_projectile_hit(hit: ProjectileHit):
    print("Projectile hit something")
    if hit is ProjectileHitNode:
        var other = hit.other
        var shape = hit.shape
        print("Other is ", other)
        print("Shape is ", shape)
        if other is Spider and shape is SpiderWeakPoint:
            other.take_damage(1)
        elif other is XtalTarget:
            other.take_damage(1)
            print("Did damage")
