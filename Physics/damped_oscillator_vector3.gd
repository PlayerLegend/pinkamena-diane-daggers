class_name DampedOscillatorVector3
extends RefCounted

var stiffness: float
var damping: float
var position: Vector3
var target: Vector3 = Vector3.ZERO
var velocity: Vector3
var acceleration: Vector3

func _init(stiff: float, damp: float = 1.0):
    stiffness = stiff
    damping = damp * 2 * sqrt(stiffness)

var delta: float:
    set(value):
        delta = value
        acceleration = stiffness * (target - position) - damping * velocity
        velocity += acceleration * delta
        position += velocity * delta
