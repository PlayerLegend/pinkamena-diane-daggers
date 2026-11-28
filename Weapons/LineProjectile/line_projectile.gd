extends Projectile

class_name LineProjectile

var fly_start: Vector3
var fly_direction: Vector3
@export var fly_speed: float = 1.0
@export var fly_finish_scene: PackedScene
@export var fly_finish_node: Node

var _is_finished: bool = false


enum ProjectileState {
    POSITION,
    DIRECTION,
}

func _init() -> void:
    top_level = true

func serialize() -> Dictionary:
    var result = {
        ProjectileState.POSITION: fly_start,
        ProjectileState.DIRECTION: fly_direction,
    }
    return result    
    
func deserialize(parameters: Dictionary, up: Vector3):
    var fpos: Vector3 = parameters.get(ProjectileState.POSITION)
    var fdir: Vector3 = parameters.get(ProjectileState.DIRECTION)
    set_path(fpos, fdir, up)

func set_path(start: Vector3, dir: Vector3, up: Vector3) -> void:
    
    fly_start = start
    fly_direction = dir
    fly_elapsed = 0
    position = start
    position_last = start
    #look_at(dir, up)
    basis = Basis.looking_at(dir, up)
    
func set_direction(dir: Vector3, up: Vector3) -> void:
    set_path(position, dir, up)

func _projectile_move(_delta: float) -> ProjectileHit:
    position = fly_start + fly_direction * fly_elapsed * fly_speed
    var space_state = get_world_3d().direct_space_state
    var query = PhysicsRayQueryParameters3D.create(position_last, position)
    var result = space_state.intersect_ray(query)
    
    if result:
        _is_finished = true
        var body = result["collider"]
        var shape_index = result["shape"]
        var owner_id = body.shape_find_owner(shape_index)
        var shape = body.shape_owner_get_owner(owner_id)

        var hit = ProjectileHitNode.new(
            self,
            body,
            shape,
            result["position"],
            fly_direction,
            result["normal"],
        )
        
        if body.has_method("_on_projectile_hit"):
            body._on_projectile_hit(hit)
        
        return hit
    else:
        return null    
