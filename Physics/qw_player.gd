class_name QWPlayer
extends PhysicsCharacter

@export var walk_gravity: float = 20
@export var walk_friction: float = 6.0
@export var walk_speed: float = 8 #64 #16
@export var walk_acceleration: float = 10.0
@export var walk_stopspeed: float = walk_speed * 0.2
@export var walk_jump_speed: float = 8
@export var walk_air_control: float = 0.1

func qw_friction(delta: float) -> void:
    var gvel = velocity.slide(ground_normal)
    var speed = gvel.length()
    if speed < 0.01:
        velocity -= gvel
        return
        
    var control = maxf(speed, walk_stopspeed);
    var drop = control * walk_friction * delta;
    var new_speed = max(speed - drop, 0)
    velocity = velocity.project(ground_normal) + gvel * new_speed / speed
    
func qw_accelerate(delta: float, wishdir: Vector3, is_on_ground: bool) -> void:
    var have_speed = wishdir.dot(velocity)

    var wishspeed = walk_speed
    var cap = wishspeed
    
    if not is_on_ground:
        cap *= walk_air_control

    var add_speed_cap = cap - have_speed
    
    if add_speed_cap <= 0:
        return
        
    var add_speed = min(add_speed_cap, walk_acceleration * delta * wishspeed)
        
    velocity += wishdir * add_speed

func qw_jump():
    var have_speed = velocity.dot(ground_normal)
    var add_speed = clamp(walk_jump_speed - have_speed, 0, walk_jump_speed)
    var vdir = velocity.slide(ground_normal).normalized()
    velocity += add_speed * (ground_normal + 0.1 * vdir).normalized()

func qw_fall(delta: float):
    velocity += -walk_gravity * delta * ground_normal

func qw_physics(delta: float, wishdir: Vector3, is_on_ground: bool, is_jumping: bool) -> PhysicsCollision:
    qw_accelerate(delta, wishdir, is_on_ground)
    if not is_on_ground:
        qw_fall(delta) 
    elif is_jumping:
        qw_jump()
    else:
        qw_friction(delta)
    return move_and_slide(delta)
