class_name PlayerNetwork
extends QWPlayer

@export var input: PlayerControllerInput
@export var camera: Node3D

var teleport: Variant = null:
    set(value):
        teleport = value
        if value is Transform3D:
            global_transform = value
            velocity = Vector3.ZERO
func _walk_physics(delta: float):
    qw_physics(
        delta, 
        get_wishdir(
            camera.global_basis, 
            input.walk
        ),
        check_onground(), 
        input.jump
    )

func _rollback_tick(delta: float, _tick, _is_fresh):
    
    if not is_multiplayer_authority() and _is_fresh:
        return
        
    if teleport is Transform3D:
        global_transform = teleport
        velocity = Vector3.ZERO
        teleport = null
    
    _walk_physics(delta)
    
func _ready():
    set_multiplayer_authority(1)
    input.set_multiplayer_authority(name.to_int())
    camera.set_multiplayer_authority(name.to_int())
