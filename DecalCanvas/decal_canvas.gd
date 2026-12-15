class_name DecalCanvas
extends Node3D

@export var decal_material: ShaderMaterial
#@export var arena_radius: float = 11.0 * 3.0
## Approximate size of a splatter in world units.
@export var splatter_world_size: float = 3.0
@export var splatter_choices: Array[CompressedTexture2D]
## How strongly the splatters glow. 0 disables emission.
@export_range(0.0, 2.0, 0.01, "or_greater") var emission_strength: float = 1.0

@export var splat_material: ShaderMaterial

@export var sub_viewport: SubViewport
@onready var camera_3d: Camera3D = $DecalSubViewport/Camera3D

func _ready() -> void:
	sub_viewport.transparent_bg = true
	sub_viewport.render_target_clear_mode = SubViewport.CLEAR_MODE_ONCE
	sub_viewport.render_target_update_mode = SubViewport.UPDATE_DISABLED
	# 1. Default filter for everything drawn inside the viewport.
	sub_viewport.canvas_item_default_texture_filter = \
		Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_NEAREST

	# 2. Decal sampling of the viewport texture (global, see note below).
	RenderingServer.decals_set_filter(RenderingServer.DECAL_FILTER_NEAREST)
	
	sub_viewport.child_entered_tree.connect(_on_subviewport_child_entered_tree)
	
	var env := Environment.new()
	env.background_mode = Environment.BG_KEEP
	camera_3d.environment = env

	await _clear_canvas_to_transparent()


## Forces the viewport to render one empty frame so its texture is initialized
## to transparent. Without this, the texture is uninitialized GPU memory until
## the first splatter is drawn, which shows up as black on some drivers.
## The decal is hidden during the render to avoid a one-frame flash.
func _clear_canvas_to_transparent() -> void:
	sub_viewport.render_target_update_mode = SubViewport.UPDATE_ONCE
	await RenderingServer.frame_post_draw
	_refresh_decal_textures()

func _refresh_decal_textures() -> void:
	decal_material.set_shader_parameter("decal_texture", sub_viewport.get_texture())

func _on_subviewport_child_entered_tree(child: Node):
	sub_viewport.render_target_update_mode = SubViewport.UPDATE_ONCE
	await RenderingServer.frame_post_draw
	# Re-assign to force the decal to pick up the updated viewport contents.
	_refresh_decal_textures()
	child.queue_free()

func add_effect(node: Node):
	var decal_size: float = decal_material.get_shader_parameter("decal_size")
	camera_3d.size = decal_size
	node.reparent(sub_viewport)

func add_splatter(world_position: Vector3, splatter_scale: float = 1.0) -> void:
	assert(!splatter_choices.is_empty())

	var decal_size: float = decal_material.get_shader_parameter("decal_size")
	if not decal_size:
		push_warning("Decal material size not set")
	var local_pos := to_local(world_position)
	var uv := Vector2(local_pos.x, local_pos.z) / decal_size + Vector2(0.5, 0.5)
	
	if uv.x < 0.0 or uv.x > 1.0 or uv.y < 0.0 or uv.y > 1.0:
		print("Splatter outside of uv")
		return
	print("Splatter uv ", uv, " in ", decal_size)
	var tex: Texture2D = splatter_choices.pick_random()
	var pixels_per_unit := sub_viewport.size.x / decal_size

	# Per-splatter random variation on top of the caller's scale.
	var random_coefficient := randf_range(0.5, 1.5)
	var world_size := splatter_world_size * splatter_scale * random_coefficient

	var sprite := Sprite2D.new()
	sprite.material = splat_material
	sprite.texture = tex
	# 3. Explicit per-sprite filter, so it doesn't depend on the parent default.
	sprite.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	sprite.position = uv * sub_viewport.size.x
	sprite.rotation = randf() * TAU
	sprite.scale = Vector2.ONE * (world_size * pixels_per_unit / tex.get_width())
	
	sub_viewport.add_child(sprite)
