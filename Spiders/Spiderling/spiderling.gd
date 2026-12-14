class_name Spiderling
extends PhysicsCharacter

@export var speed: float = 8.0

var is_chasing: bool = true

var is_chasing_cooldown: float
var wander_dir: Vector3

@export var wander_time = 0.4
@export var chase_time = 0.2

func _ready():
	var rollback_synchronizer := RollbackSynchronizer.new()
	rollback_synchronizer.root = self
	rollback_synchronizer.enable_prediction = true
	rollback_synchronizer.state_properties = [
		":transform",
		":wander_dir",
		":is_chasing",
		":is_chasing_cooldown",
	]
	add_child(rollback_synchronizer)
	rollback_synchronizer.process_settings()
	
	var tick_interpolator := TickInterpolator.new()
	tick_interpolator.root = self
	tick_interpolator.properties = [
		":transform",
	]
	add_child(tick_interpolator)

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

func _rollback_tick(delta: float, _tick, _is_fresh):
	if not visible:
		return
		
	if not is_multiplayer_authority() and _is_fresh:
		return
		
	var player = _helper_find_player()
	
	if is_chasing_cooldown <= 0:
		is_chasing = not is_chasing
		
		if is_chasing:
			is_chasing_cooldown = chase_time
		else:
			is_chasing_cooldown = wander_time
			wander_dir.x = randf_range(-1,1)
			wander_dir.z = randf_range(-1,1)
			wander_dir = wander_dir.normalized()
	else:
		is_chasing_cooldown -= delta

	var mat = $MeshInstance3D.get_active_material(0)
	print(mat.get_shader_parameter("vat_walk_vfcount"))
	print(mat.get_shader_parameter("vat_walk_position").get_size())

	if player:
		var dir: Vector3
		if is_chasing:
			dir = player.position - position
			dir.y = 0
			dir = dir.normalized()
		else:
			dir = wander_dir
		
		velocity = dir * speed;
		
	if not velocity.is_zero_approx():
		quaternion = quaternion.slerp(
			Basis.looking_at(-velocity).get_rotation_quaternion(), 
			1.0 - exp(-delta * 10.0)
		)
	position.y = 0
	move_and_slide(delta)
		
