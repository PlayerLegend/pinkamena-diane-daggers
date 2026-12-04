class_name WeaponLettersStream
extends WeaponLetters

var rate: float = 1000 #20.0
var cooldown: float

var shot_delta = 1.0 / rate

var count = 0

func _process(delta: float):
    if cooldown < shot_delta:
        cooldown += delta

func _can_fire() -> bool:
    if cooldown < 0:
        print("Exhausted after ", count)
        count = 0
        return false
    count += 1
    return true

func _after_fire(_projectile: Node):
    cooldown -= shot_delta
    
