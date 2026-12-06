class_name DampedOscillatorVector2
extends RefCounted

var stiffness: float
var damping: float
var position: Vector2
var target: Vector2 = Vector2.ZERO
var velocity: Vector2
var acceleration: Vector2

func _init(stiff: float, damp: float = 1.0):
    stiffness = stiff
    damping = damp * 2 * sqrt(stiffness)

var delta: float:
    set(value):
        delta = value
        acceleration = stiffness * (target - position) - damping * velocity
        velocity += acceleration * delta
        position += velocity * delta
