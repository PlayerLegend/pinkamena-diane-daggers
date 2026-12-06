extends Node3D

var cooldown: float
@export var spider_1: Spider1

func _physics_process(delta: float) -> void:
    if cooldown < 0:
        spider_1.launch_egg()
        cooldown = 1.0
    else:
        cooldown -= delta
