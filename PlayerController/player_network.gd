class_name PlayerNetwork
extends QWPlayer

@export var input: PlayerControllerInput
@export var camera: Node3D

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
        
    _walk_physics(delta)

func _ready():
    set_multiplayer_authority(1)
    input.set_multiplayer_authority(name.to_int())
    camera.set_multiplayer_authority(name.to_int())

    var rollback_synchronizer := RollbackSynchronizer.new()
    rollback_synchronizer.root = self
    rollback_synchronizer.enable_prediction = true
    rollback_synchronizer.state_properties = [
        ":transform",
        ":velocity",
    ]
    add_child(rollback_synchronizer)
    rollback_synchronizer.process_settings()
    
    var tick_interpolator := TickInterpolator.new()
    tick_interpolator.root = self
    tick_interpolator.properties = [
        ":transform",
    ]
    add_child(tick_interpolator)
