class_name SpiderEgg
extends StaticBody3D

@export var height: float = 1.5
@export var velocity: Vector3
@export var lifetime: float = 10.0
@export var keepout: Area3D
@export var spatial_hash: SpatialHashPlane:
    set(value):
        spatial_hash = value
        if spatial_hash:
            spatial_hash.insert(self)

signal spider_egg_finished(egg: SpiderEgg)

var _position_oscillator: DampedOscillatorVector3

func _physics_avoid(delta: float):
    if not spatial_hash:
        return
        
    var direction := spatial_hash.dir_to_centroid(self)
    if not direction.is_zero_approx():
        _position_oscillator.velocity -= delta * direction / direction.length_squared()
    
func _physics_process(delta: float) -> void:
    
    if not _position_oscillator:
        _position_oscillator = DampedOscillatorVector3.new(15, 0.1)
        _position_oscillator.position = position
        _position_oscillator.velocity = velocity
    
    _position_oscillator.position = position
    _position_oscillator.target = Vector3(
        position.x,
        height,
        position.z,
    )
    _position_oscillator.delta = delta
    position = _position_oscillator.position
    
    lifetime -= delta
    
    if lifetime <= 0:
        spider_egg_finished.emit(self)
        queue_free()
        
    _physics_avoid(delta)
