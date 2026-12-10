class_name Spider
extends PhysicsCharacter

@export var health: int = 25
@export var arena_radius: float = 11 * 3
#@export var weak_point: StaticBody3D
@export var visual_mesh: SpiderMesh
@export var animation_tree: AnimationTree
@export var egg_scene: PackedScene
var dead_time: float
@export var hit_sound: AudioStreamPlayer3D
@export var attack_frequency: float = 2.0
@export var auto_place: bool = true

var gem_count: int = 0
var attack_cooldown: float = 0.1

func _ready_network():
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
    
func _ready():
    super()
    assert(egg_scene)
    add_to_group("spiders")
    _ready_network()
    
func take_damage(amount: int):
    visual_mesh.flash()
    hit_sound.play()
    health -= amount
    if health <= 0:
        var playback: AnimationNodeStateMachinePlayback = animation_tree.get("parameters/playback")
        playback.travel("die")

func _helper_find_player() -> PlayerController:
    var dist = INF
    var result = null
    for player in get_tree().get_nodes_in_group("chase_targets"):
        assert(player is PlayerController)
        var player_dist = (player.global_position - global_position).length_squared()
        if player_dist < dist:
            result = player
            dist = player_dist
    return result

func _helper_get_avoid_dir(player: PlayerController) -> Vector3:
    if not player:
        return Vector3(0,0,0)
    var dot = player.look_direction.dot(global_basis.x)
    if abs(dot) > 0.2:
        return Vector3(0,0,0)
    
    var dir = position.normalized().cross(Vector3.UP)
    if dot < 0:
        dir = -dir
    return dir

func _get_launch_dir():
    var dir = -basis.z + basis.x * randf_range(-1,1) * 0.3 + basis.y * 0.3
    return dir.normalized()

func launch_egg():
    var egg: SpiderEgg = egg_scene.instantiate()
    get_parent().add_child(egg)
    egg.velocity = _get_launch_dir() * 8.0
    egg.position = self.position

func _process_attack(delta: float):
    if not is_multiplayer_authority():
        return
    
    if gem_count <= 0:
        attack_cooldown = attack_frequency
    elif attack_cooldown < 0:
        attack_cooldown = attack_frequency
        launch_egg()
        gem_count -= 1
    else:
        attack_cooldown -= delta

func _rollback_tick(delta: float, _tick, _is_fresh):
    
    #delta *= NetworkTime.physics_factor
    
    if not is_multiplayer_authority() and _is_fresh:
        return
    
    if health <= 0:
        dead_time += delta
        if dead_time > 5.0:
            queue_free()
        return
    
    _process_attack(delta)
    
    var goal_position = position.normalized() * arena_radius
    goal_position.y = position.y
    
    var player := _helper_find_player()
    
    var maxspeed = 1.5
    if player:
        var avoid_dir := _helper_get_avoid_dir(player)
        goal_position += avoid_dir * maxspeed
        var target_basis := global_transform.looking_at(player.position, Vector3.UP).basis
        global_transform.basis = global_transform.basis.slerp(target_basis, delta)
    velocity = goal_position - position
    var speed = velocity.length()
    if speed > maxspeed:
        velocity *= maxspeed / speed
    move_and_slide(delta)
