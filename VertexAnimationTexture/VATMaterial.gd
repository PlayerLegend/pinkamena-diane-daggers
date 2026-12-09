@tool

class_name VATMaterial
extends ShaderMaterial

const COUNT_SUFFIX := "_vfcount"

# Values of compress/mode in .import files
const COMPRESS_LOSSLESS := 0
const COMPRESS_VRAM_UNCOMPRESSED := 3

# Captures the shared base ("vat_walk") from "vat_walk_position" / "vat_walk_normal"
static var _vat_re := RegEx.create_from_string("^(vat_.+)_(position|normal)$")

var _watched := {}  # texture param name -> Texture2D we connected to


func _set(property: StringName, value: Variant) -> bool:
    if property.begins_with("shader_parameter/"):
        var param := StringName(property.trim_prefix("shader_parameter/"))
        if _vat_base(param):
            _watch(param, value as Texture2D)
    return false  # let ShaderMaterial store the texture as usual


## Use this from code instead of set_shader_parameter() for VAT textures.
func set_texture_parameter(param: StringName, tex: Texture2D) -> void:
    set_shader_parameter(param, tex)
    if _vat_base(param):
        _watch(param, tex)


## Returns "vat_*" for a VAT texture param, or "" if it isn't one.
func _vat_base(param: StringName) -> String:
    var m := _vat_re.search(param)
    return m.get_string(1) if m else ""


func _watch(param: StringName, tex: Texture2D) -> void:
    var old: Texture2D = _watched.get(param)
    if old and old.changed.is_connected(_on_texture_changed):
        old.changed.disconnect(_on_texture_changed)

    _watched[param] = tex
    if tex:
        tex.changed.connect(_on_texture_changed.bind(param))
    _on_texture_changed(param)


func _on_texture_changed(param: StringName) -> void:
    var tex: Texture2D = _watched.get(param)
    if tex and Engine.is_editor_hint():
        _validate_import(param, tex)
    _update_count(_vat_base(param))


func _update_count(base: String) -> void:
    var pos: Texture2D = _watched.get(StringName(base + "_position"))
    var nrm: Texture2D = _watched.get(StringName(base + "_normal"))

    var count := Vector2i.ZERO
    if pos:
        count = Vector2i(pos.get_size())
    elif nrm:
        count = Vector2i(nrm.get_size())

    if pos and nrm and Vector2i(pos.get_size()) != Vector2i(nrm.get_size()):
        push_error("VAT pair '%s' size mismatch: position %s vs normal %s (on %s)" % [
            base, Vector2i(pos.get_size()), Vector2i(nrm.get_size()), _material_name()])

    set_shader_parameter(StringName(base + COUNT_SUFFIX), count)


func _validate_import(param: StringName, tex: Texture2D) -> void:
    var path := tex.resource_path
    # Skip runtime-created or embedded textures (no .import file)
    if path.is_empty() or path.contains("::"):
        return

    var cfg := ConfigFile.new()
    if cfg.load(path + ".import") != OK:
        return

    var where := "%s (%s on %s)" % [path, param, _material_name()]

    var mode: int = cfg.get_value("params", "compress/mode", -1)
    if mode != COMPRESS_LOSSLESS and mode != COMPRESS_VRAM_UNCOMPRESSED:
        push_error("VAT texture must use Lossless compression: " + where)

    if cfg.get_value("params", "mipmaps/generate", false):
        push_error("VAT texture must have mipmaps disabled: " + where)


func _material_name() -> String:
    return resource_path if resource_path else "unsaved material"
