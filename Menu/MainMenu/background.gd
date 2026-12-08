extends Node3D

var boid_cooldown: float
@export var boid_sim: BoidSim
@export var boid_spawn_point: Marker3D
@export var boid_target_point: Marker3D

func _random_boid_position():
    var result = Vector3(randf_range(-1,1),0,randf_range(-0.1,0.1)) * 1.5
    return boid_spawn_point.position + result

func _ready():
    boid_target_point.add_to_group("chase_targets")
    visibility_changed.connect(_on_visibility_changed)

func _physics_process(delta: float) -> void:
    if not visible:
        return
    if boid_cooldown <= 0:
        boid_cooldown = 0.4
        var boid_position = _random_boid_position()
        
        #var type_index = boid_sim.get_type_index(boid_type)
        var boid_rotation = Quaternion.from_euler(
            Vector3(
                randf_range(-1,1),
                randf_range(-1,1),
                randf_range(-1,1)
            ) * PI
        )
        boid_sim.add_boid(
            0,
            Transform3D(
                #Basis.looking_at(Vector3.ZERO), 
                boid_rotation,
                boid_position
            ),
            #Vector3.ZERO,
            Vector3(0,1,0) * randf_range(0, 0.2), 
            0
        )
    else:
        boid_cooldown -= delta
        
    for boid in boid_sim.get_boids_in_near_radius(boid_target_point.position, 10.0):
        print("Removed boid ", boid)
        boid_sim.remove(boid)
    
func _on_visibility_changed() -> void:
    boid_sim.clear()
    if visible:
        boid_target_point.add_to_group("chase_targets")
    else:
        boid_target_point.remove_from_group("chase_targets")
