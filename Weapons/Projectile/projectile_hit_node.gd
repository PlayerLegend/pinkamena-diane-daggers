class_name ProjectileHitNode
extends ProjectileHit

var other: Node3D
var shape: Node3D

func _init(p_other, p_shape, p_projectile, p_position, p_path, p_normal):
    super(p_projectile, p_position, p_path, p_normal)
    other = p_other
    shape = p_shape
