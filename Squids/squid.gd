class_name Squid
extends PhysicsCharacter

@export var arena_radius: float = 11 * 3 * 1.05

#@export var rollback_synchronizer: RollbackSynchronizer

@export var xtal_scene: PackedScene
@export var spawn_count: Array[int]
@export var spawn_rate: float = 0.05
@export var attack_rate: float = 20
@export var spawn_output: Node3D
@export var boid_sim: BoidSim

@export var pain_sound: AudioStreamPlayer3D
@export var death_sound: AudioStreamPlayer3D

var spawn_cooldown: float
var attack_cooldown: float = 2
var did_spawn_index: int = 999
var did_spawn_count: int
var xtal_count: int

var _set_path: bool
var _set_start: Vector3
var _set_end: Vector3

var _path_start: Vector3
var _path_direction: Vector3
var _path_distance: float
var _path_time: float

var _dead_time: float

func _ready_xtals():
    for child in get_children():
        if child is XtalTarget:
            xtal_count += 1
            child.xtal_died.connect(_xtal_died)
    

func _ready_multiplayer():
    
    var rollback_synchronizer := RollbackSynchronizer.new()
    rollback_synchronizer.root = self
    rollback_synchronizer.enable_prediction = true
    rollback_synchronizer.state_properties = [
        ":_path_start",
        ":_path_direction",
        ":_path_distance",
        ":_path_time",
    ]
    add_child(rollback_synchronizer)
    rollback_synchronizer.process_settings()
    
    var tick_interpolator := TickInterpolator.new()
    tick_interpolator.root = self
    tick_interpolator.properties = [
        ":transform",
    ]
    add_child(tick_interpolator)

func _ready():
    super()
    _ready_xtals()
    _ready_multiplayer()
    
func spawn_boid(type_index: int):
    
    assert(spawn_output)
    var offs = Vector3(randf_range(-1,1), 5, randf_range(-1,1)).normalized()
    var new_vel = 3 * offs
    var new_xform = spawn_output.global_transform
    new_xform.basis = Basis.looking_at(offs)
    boid_sim.add_boid(type_index, new_xform, new_vel, 0)

func _physics_attack_idle(delta: float):
    if not boid_sim:
        push_warning("Missing Boidsim")
        return
    attack_cooldown -= delta
    spawn_cooldown -= delta
    
    if spawn_cooldown >= 0:
        return
    
    spawn_cooldown = spawn_rate
    
    while true:
        if did_spawn_index >= len(spawn_count):
            return
            
        var count = spawn_count[did_spawn_index]
        
        if did_spawn_count >= count:
            did_spawn_index += 1
            did_spawn_count = 0
            continue
        
        did_spawn_count += 1
        
        spawn_boid(did_spawn_index)
        
        return

func attack():
    attack_cooldown = attack_rate
    did_spawn_count = 0
    did_spawn_index = 0

func set_path(start: Vector3, end: Vector3):
    sync_to_physics = false
    _set_path = true
    global_position = start
    _set_start = start
    _set_end = end

func _physics_move(delta: float):
    _path_time += delta
    
    if _set_path:
        _set_path = false
        _path_start = _set_start
        var dir = _set_end - _set_start
        _path_distance = dir.length()
        _path_direction = dir.normalized()
        _path_time = 0
    
    var speed = 0.4
    var distance = min(_path_time * speed, _path_distance)
    
    slide_to_position(_path_start + distance * _path_direction)
    
func _physics_spin(delta: float):
    if xtal_count <= 0:
        _dead_time += delta
        rotation.y += delta * _dead_time * 5 + delta / 0.314
        if _dead_time >= 8.0:
            queue_free()
    else:
        rotation.y += delta / PI

func _rollback_tick(delta: float, _tick, _is_fresh):
    if not visible:
        return
        
    if not is_multiplayer_authority() and _is_fresh:
        return
    
    if xtal_count <= 0:
        position.y -= delta
        collision_layer = 0
        return
    
    _physics_attack_idle(delta)
    
    if attack_cooldown < 0:
        attack()
    
    _physics_spin(delta)
    _physics_move(delta)

func drop_xtal(where: Transform3D):
    var new_xtal = xtal_scene.instantiate()
    get_parent().add_child(new_xtal)
    new_xtal.global_transform = where

func _xtal_died(xtal: XtalTarget):
    xtal_count -= 1
    if xtal_count == 0:
        if death_sound:
            death_sound.play()
    if is_multiplayer_authority():
        drop_xtal(xtal.global_transform)

func _xtal_damaged(_xtal: XtalTarget):
    if pain_sound:
        pain_sound.play()
    
