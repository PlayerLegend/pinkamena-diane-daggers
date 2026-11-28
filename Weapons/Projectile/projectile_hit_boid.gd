class_name ProjectileHitBoid
extends ProjectileHit

var boidsim: BoidSim
var boid: int

func _init(p_boidsim, p_boid, p_projectile, p_position, p_path, p_normal):
    super(p_projectile, p_position, p_path, p_normal)
    boidsim = p_boidsim
    boid = p_boid
