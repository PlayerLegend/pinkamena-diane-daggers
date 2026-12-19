extends Node3D

@export var boid_flock: BoidFlockSpatialHash
#@export var boid_sim: BoidSim
@export var spiderling_sim: SpiderlingSim
@export var afterimage_spawner: AfterimageSpawner

func _ready():
	assert(boid_flock)
	child_entered_tree.connect(_on_child_entered_tree)

func _on_child_entered_tree(node: Node):
	if node is Projectile:
		node.projectile_hit.connect(_on_projectile_hit)
		afterimage_spawner.add_projectile(node)
	if node is LetterProjectile:
		node.boid_flock = boid_flock
		node.spiderling_sim = spiderling_sim

func _on_projectile_hit(hit: ProjectileHit):
	if hit is ProjectileHitNode:
		var other = hit.other
		var shape = hit.shape
		if other is Spider and shape is SpiderWeakPoint:
			other.take_damage(1)
		elif other is XtalTarget:
			other.take_damage(1)
		elif other is SpiderEgg:
			other.take_damage(1)
