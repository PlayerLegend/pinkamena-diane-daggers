extends QWPlayer

class_name PlayerController

@export var guide_action_look:GUIDEAction
@export var body_light: PlayerLight
@export var camera_offset: float = 0.5
@export var weapons_controller: PlayerControllerWeapons
@onready var xtal_pickup_sound: AudioStreamPlayer3D = $XtalPickupSound
@onready var hoof_translation: Node3D = $HoofTranslation
@onready var hoof_rotation: Node3D = $HoofTranslation/HoofRotation
@onready var hoof_skel: Skeleton3D = $HoofTranslation/HoofRotation/HoofVisual/HoofArmature/Skeleton3D
@onready var projectile_source: Marker3D = $HoofTranslation/HoofRotation/HoofVisual/ProjectileSource

var attack_charge: float:
    get():
        return weapons_controller.attack_charge

var _teleport_to: Variant = null

@export var projectile_parent: Node:
    set(value):
        weapons_controller.projectile_parent = value
    get:
        return weapons_controller.projectile_parent
        
signal attack_power_changed(player: PlayerController)

var attack_power: int:
    set(value):
        if value != weapons_controller.attack_power:
            attack_power_changed.emit(self)
            body_light.energy_scale = 10.0
            if value > weapons_controller.attack_power:
                xtal_pickup_sound.play()
        weapons_controller.attack_power = value
    get:
        return weapons_controller.attack_power

var _light_fade_target: float

@export var enable_light: bool:
    set(value):
        if value:
            _light_fade_target = 1.0
        else:
            _light_fade_target = 0
        enable_light = value
        print("Set enable light to ", _light_fade_target)
        
@onready var input = $Input
@export var camera: Node3D
@onready var rollback_synchronizer = $RollbackSynchronizer
#@onready var projectile_source = $CamLook/Camera3D/Attack
@onready var camera_controller = $CamLook
@onready var audio_jump: AudioStreamPlayer = $AudioJump
@export var audio_jump_land: AudioStream
@export var audio_jump_bhop: AudioStream

var up_direction := Vector3(0,1,0)
var explosion_knock: Vector3 # needs to be applied during _rollback_tick

var look_direction: Vector3

func _process(delta: float):
    var shot_fac = -weapons_controller.attack_charge * 0.6
    hoof_rotation.transform = camera_controller.transform
    hoof_translation.position = hoof_rotation.basis.z * shot_fac
    var bone_idx = hoof_skel.find_bone("Hoof.003")
    var bone_global = hoof_skel.global_transform * hoof_skel.get_bone_global_pose(bone_idx)
    #projectile_source.global_transform = bone_global
    #weapons_controller.global_transform = bone_global
    
    var light_decay = delta
    if body_light.energy_scale > 1.0:
        light_decay *= 10
    body_light.energy_scale = lerp(body_light.energy_scale, _light_fade_target, light_decay)
    var local_direction = quaternion.inverse() * up_direction
    camera_controller.position = camera_controller.position.slerp(local_direction * camera_offset, delta)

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
        
    if _teleport_to != null:
        assert(_teleport_to is Transform3D)
        global_transform = _teleport_to
        _teleport_to = null
        velocity = Vector3.ZERO
    
    _walk_physics(delta)
    
func teleport(target: Transform3D):
    _teleport_to = target
    global_transform = target
    velocity = Vector3.ZERO
    
func _helper_find_spawn() -> Node3D:
    return get_tree().get_nodes_in_group("player_spawns").pick_random()

func respawn() -> void:
    var target_spawn = _helper_find_spawn()
    transform = target_spawn.transform

func set_mouse_scale(mouse_scale: float):
    if not input.is_multiplayer_authority():
        return
    
    camera_controller.set_mouse_scale(mouse_scale)    

func get_camera_global_transform():
    return camera.global_transform

func set_chase_group():
    if visible:
        add_to_group("chase_targets")
    else:
        remove_from_group("chase_targets")
        
func _on_visibility_changed():
    set_chase_group()

func _on_just_landed(_node):
    if input.jump:
        audio_jump.stream = audio_jump_bhop
    else:
        audio_jump.stream = audio_jump_land
    audio_jump.play()

func _ready():
    await get_tree().process_frame
    body_light.energy_scale = 0
    set_chase_group()
    visibility_changed.connect(_on_visibility_changed)
    set_multiplayer_authority(1)
    input.set_multiplayer_authority(name.to_int())
    camera.set_multiplayer_authority(name.to_int())
    camera_controller.set_multiplayer_authority(name.to_int())
    rollback_synchronizer.process_settings()
    just_landed.connect(_on_just_landed)
    respawn()
    if input.is_multiplayer_authority():
        camera.current = true
    else:
        body_light.hide()
