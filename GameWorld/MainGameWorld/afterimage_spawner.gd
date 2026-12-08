class_name AfterimageSpawner
extends Node3D


@export var boid_sim: BoidSim
#@onready var mesh_instance_3d: MeshInstance3D = $MeshInstance3D
@export var afterimage_material: StandardMaterial3D

func _on_boid_removed(
    state: BoidState
    ):
    print("Got boid removed signal in afterimage spawner")
    print("Removed boid")
    if state.health > 0:
        return
    var afterimage := Afterimage.new()
    add_child(afterimage)
    afterimage.global_transform = state.transform
    afterimage.mesh = state.type.mesh
    afterimage.material_override = afterimage_material
    #var splatter = splatter_scene.instantiate()
    #get_tree().current_scene.add_child(splatter)
    #splatter.place(BoidManager.get_boid_position(boid))

func _on_projectile_hit(hit: ProjectileHit):
    var projectile = hit.projectile
    if projectile is LetterProjectile:
        var afterimage := Afterimage.new()
        add_child(afterimage)
        afterimage.global_transform = projectile.transform
        afterimage.mesh = projectile.mesh
        afterimage.material_override = afterimage_material

func add_projectile(projectile: Projectile):
    projectile.projectile_hit.connect(_on_projectile_hit)

func _ready():
    assert(boid_sim)
    boid_sim.boid_removed.connect(_on_boid_removed)
