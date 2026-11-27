class_name PreambleWorld
extends GameWorld
@onready var start_game_trigger: Area3D = $StartGameTrigger

@onready var omni_light_3d: OmniLight3D = $OmniLight3D

@onready var _light_energy_target: float = omni_light_3d.light_energy

@export var arena: GameArena


@export var next_world: PackedScene
@onready var beckon: Node3D = $Beckon
@export var start_sounds: Array[AudioStream]
@export var decal_material: ShaderMaterial

func _ready() -> void:
    assert(arena)
    start_game_trigger.body_entered.connect(_on_start_game_trigger_body_entered)
    omni_light_3d.light_energy = 0.01
    assert(decal_material)
    decal_material.set_shader_parameter("decal_texture", Texture.new())

func _light_waiver() -> float:
    return (1.0 + 0.5 * sin(Time.get_ticks_msec() / 1000.0))

func _process(delta: float) -> void:
    super(delta)
    var target = _light_energy_target
    if beckon.visible:
        target += _light_waiver()
    omni_light_3d.light_energy = lerp(
        omni_light_3d.light_energy, 
        target, 
        delta * 6
    )
    
    if omni_light_3d.light_energy < 0.001:
        finish_world(next_world)
    
        
func _on_start_game_trigger_body_entered(body: Node3D) -> void:
    if arena.time < 0.2:
        return
    if body is PlayerController:
        _light_energy_target = 0
        beckon.visible = false
        play_sound(start_sounds.pick_random())
    
func add_player(player: PlayerController):
    super(player)
    player.projectile_parent = null
    player.visible = false
    arena.add_player(player)
    print("Player ", player, " set to position ", player.global_position)
