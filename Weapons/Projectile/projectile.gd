extends Node3D

class_name Projectile

@export var fly_spawn: PackedScene
@export var fly_elapsed_max: float = 1
var fly_elapsed: float

var position_last: Vector3

signal projectile_hit(hit: ProjectileHit)

func _projectile_move(_delta: float) -> ProjectileHit:
    return null
    
#func _rollback_tick(delta: float, _tick, _is_fresh):
func _process(delta: float):
    #if not is_multiplayer_authority() and _is_fresh:
        #return
        
    if fly_elapsed > fly_elapsed_max:
        queue_free()
        return
        
    position_last = position
    
    fly_elapsed += delta
    
    var hit = _projectile_move(delta)
    
    if hit:
        projectile_hit.emit(hit)
    
