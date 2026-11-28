class_name ProjectileHit
extends RefCounted

var projectile: Node3D
var position: Vector3
var path: Vector3
var normal: Vector3

func _init(p_projectile, p_position, p_path, p_normal):
    projectile = p_projectile
    position = p_position
    path = p_path
    normal = p_normal
