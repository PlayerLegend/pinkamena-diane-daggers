class_name PlayerLook
extends Node3D

@export var weapon: Node3D
@export var viewmodel: Node3D

@export var guide_action_look:GUIDEAction
@export var physics_character: PhysicsCharacter

var _roll_oscillator: DampedOscillatorFloat
var _jump_oscillator: DampedOscillatorFloat
var _lean_oscillator: DampedOscillatorFloat
var _viewmodel_oscillator: DampedOscillatorVector3
var _mouse_scale: float = 1.0/300.0

func _get_roll() -> float:
    var forward := -global_basis.z
    var ground := physics_character.ground_normal
    var target := ground - forward * ground.dot(forward)   # strip pitch
    if target.length_squared() < 0.0001:
        return 0.0                        # looking straight up/down
    target = target.normalized()
    return atan2(global_basis.y.cross(target).dot(forward), global_basis.y.dot(target))
    
func _get_viewmodel_look(delta: float) -> Quaternion:
    var add_vec = guide_action_look.value_axis_3d + Vector3(0,0,1) * guide_action_look.value_axis_3d.x
    _viewmodel_oscillator.position += add_vec / 5.0
    _viewmodel_oscillator.delta = delta
    #var look_axis = _viewmodel_oscillator.position
    #if _viewmodel_oscillator.position.is_zero_approx():
        #return Quaternion.IDENTITY
    var look_axis = _mouse_scale * _viewmodel_oscillator.position
    var look_length = look_axis.length()
    if is_zero_approx(look_length):
        return Quaternion.IDENTITY
    return Quaternion(look_axis / look_length, look_length)
    
func _get_mouselook() -> Quaternion:
    var look_axis = -guide_action_look.value_axis_3d * _mouse_scale
    if look_axis.is_zero_approx():
        return Quaternion.IDENTITY
    var look_length = look_axis.length()
    return Quaternion(look_axis / look_length, look_length)
    
func _get_accel_knock(delta: float) -> Quaternion:
    _jump_oscillator.velocity += delta * physics_character.acceleration.dot(physics_character.ground_normal)
    _jump_oscillator.delta = delta
    return Quaternion(Vector3.RIGHT, -0.15 * _jump_oscillator.position)

func _get_roll_fix(delta: float, pitch_roll: Vector2):
    var pitch := pitch_roll.x
    var limit = deg_to_rad(45)
    
    delta *= max(0, 1.0 - abs(pitch) / limit)
    
    _roll_oscillator.position = pitch_roll.y
    _roll_oscillator.delta = delta
    
    return Quaternion(Vector3.BACK, _roll_oscillator.velocity * delta)
    
func _get_velocity_roll(delta: float):
    var walk_basis = physics_character.get_walk_basis(global_basis)
    var fac = physics_character.acceleration.dot(walk_basis.x)
    _lean_oscillator.target = atan(fac) * 0.003
    _lean_oscillator.delta = delta
    return Quaternion(Vector3.FORWARD, _lean_oscillator.position)
    
func _process(delta: float) -> void:
    var pitch_roll := physics_character.get_pitch_roll(basis)
    
    weapon.quaternion *= _get_mouselook()
    weapon.quaternion *= _get_roll_fix(delta, pitch_roll)
    weapon.quaternion *= _get_velocity_roll(delta)
    quaternion = weapon.quaternion
    quaternion *= _get_accel_knock(delta)
    viewmodel.quaternion = _get_viewmodel_look(delta)
    
func _on_set_mouse_scale(mscale: float, _area:float, _degrees: float):
    _mouse_scale = mscale
    
func _ready():
    _roll_oscillator = DampedOscillatorFloat.new(400)
    _jump_oscillator = DampedOscillatorFloat.new(70)
    _lean_oscillator = DampedOscillatorFloat.new(400)
    _viewmodel_oscillator = DampedOscillatorVector3.new(400)
    var mouse_scale = Config.get_mouse_scale()
    Config.signal_set_mouse_scale.connect(_on_set_mouse_scale)
    if mouse_scale:
        _mouse_scale = mouse_scale
        
