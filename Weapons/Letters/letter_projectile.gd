class_name LetterProjectile
extends LineProjectile
@onready var mesh_instance_3d: MeshInstance3D = $MeshInstance3D
@export var projectile_material: Material
@export var splatter_scene: PackedScene
@export var boid_sim: BoidSim

var mesh: Mesh:
    set(value):
        mesh_instance_3d.mesh = value
        if mesh_instance_3d.mesh and projectile_material:
            mesh_instance_3d.set_surface_override_material(0, projectile_material)

func _ready() -> void:
    add_to_group("avoid_targets")
    mesh = mesh
    assert(boid_sim)
    

func _projectile_move(delta: float) -> ProjectileHit:
    super(delta)
    if not boid_sim:
        push_warning("Boidsim not set in projectile")
        queue_free()
        return null
    
    var boid: int = boid_sim.raycast(position_last, position - position_last)
    
    if boid < 0:
        return null
    
    queue_free()
    
    return ProjectileHitBoid.new(boid_sim, boid, self, position, fly_direction, -fly_direction)
    
func _fly_physics_hit(other: Node3D, shape: CollisionShape3D) -> void:
    
    if other is XtalTarget:
        other.take_damage(1)
    if other is Spider:
        if shape is SpiderWeakPoint:
            other.take_damage(1)
    queue_free()
