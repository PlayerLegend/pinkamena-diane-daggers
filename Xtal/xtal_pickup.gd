class_name XtalPickup
extends PhysicsCharacter

@export var target_height: float = 1
@onready var hum_sound: AudioStreamPlayer3D = $HumSound

var _position_oscillator: DampedOscillatorVector3
@export var keepout: Area3D

var time: float

var rest_height: float = 0.3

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
    sync_to_physics = false
    hum_sound.play()
    _ready_network()

func _helper_find_spider() -> Spider:
    var dist = INF
    var result = null
    for spider in get_tree().get_nodes_in_group("spiders"):
        if spider is Spider:
            if spider.health <= 0:
                continue
            var spider_dist = (spider.global_position - global_position).length_squared()
            if spider_dist < dist:
                result = spider
                dist = spider_dist
    print("Got spider ", result)
    return result

func _helper_find_player() -> PlayerController:
    var dist = INF
    var result = null
    for player in get_tree().get_nodes_in_group("chase_targets"):
        if player is PlayerController:
            if not player.visible:
                continue
            var player_dist = (player.global_position - global_position).length_squared()
            if player_dist < dist:
                result = player
                dist = player_dist
    return result

func _helper_fly_to_spider(delta: float, spider: Spider):
    
    if (spider.global_position - global_position).length_squared() < 0.5:
        spider.gem_count += 1
        queue_free()
        return
        
    var wishdir = (spider.global_position - global_position).normalized()
    
    position += wishdir * 3 * delta
    _position_oscillator.velocity = Vector3.ZERO
    _position_oscillator.position = position
    
func _helper_fly_to_player(delta: float, player: PlayerController):
    if not player:
        return
        
    if (player.global_position - global_position).length_squared() < 0.5:
        player.attack_power += 1
        queue_free()
        return
        
    if is_zero_approx(player.attack_charge):
        _position_oscillator.target = player.position
    else:
        _position_oscillator.target = position
        _position_oscillator.target.y = rest_height
        
    for body in keepout.get_overlapping_bodies():
        if body is XtalPickup:
            var direction = position - body.position
            if not direction.is_zero_approx():
                _position_oscillator.velocity += delta * direction / direction.length_squared()
        
    _position_oscillator.delta = delta
    position = _position_oscillator.position
    
    if position.y < rest_height:
        _position_oscillator.velocity.y = 0
        position.y = rest_height
    
func _rollback_tick(delta: float, _tick, _is_fresh):
    
    print("Here")
    if not is_multiplayer_authority() and _is_fresh:
        return

    if not _position_oscillator:
        _position_oscillator = DampedOscillatorVector3.new(10, 0.5)
        _position_oscillator.position = position
        _position_oscillator.target = position
        _position_oscillator.velocity = Vector3(randf_range(-1,1), 0, randf_range(-1,1)) * 3.0
    
    time += delta

    rotation = rotation.lerp(Vector3(0,0,0), delta)
    var spider := _helper_find_spider()
    if spider:
        _helper_fly_to_spider(delta, spider)
    else:
        var player := _helper_find_player()
        _helper_fly_to_player(delta, player)
        
