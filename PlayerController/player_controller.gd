extends PlayerNetwork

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
        
@onready var rollback_synchronizer = $RollbackSynchronizer
@onready var camera_controller = $CamLook
@onready var audio_jump: AudioStreamPlayer = $AudioJump
@export var audio_jump_land: AudioStream
@export var audio_jump_bhop: AudioStream

var look_direction: Vector3

func _process(delta: float):
    var shot_fac = -weapons_controller.attack_charge * 0.6
    hoof_rotation.transform = camera_controller.transform
    hoof_translation.position = hoof_rotation.basis.z * shot_fac
    var bone_idx = hoof_skel.find_bone("Hoof.003")
    var bone_global = hoof_skel.global_transform * hoof_skel.get_bone_global_pose(bone_idx)
    
    var light_decay = delta
    if body_light.energy_scale > 1.0:
        light_decay *= 10
    body_light.energy_scale = lerp(body_light.energy_scale, _light_fade_target, light_decay)
    var local_direction = quaternion.inverse() * ground_normal
    camera_controller.position = camera_controller.position.slerp(local_direction * camera_offset, delta)


func _helper_find_spawn() -> Node3D:
    return get_tree().get_nodes_in_group("player_spawns").pick_random()

func respawn() -> void:
    var target_spawn = _helper_find_spawn()
    transform = target_spawn.transform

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
    super()
    await get_tree().process_frame
    body_light.energy_scale = 0
    set_chase_group()
    visibility_changed.connect(_on_visibility_changed)
    rollback_synchronizer.process_settings()
    just_landed.connect(_on_just_landed)
    respawn()
