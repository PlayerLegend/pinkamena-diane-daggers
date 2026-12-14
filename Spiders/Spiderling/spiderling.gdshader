shader_type spatial;

uniform sampler2D vat_walk_position : filter_nearest, repeat_disable;
uniform sampler2D vat_walk_normal : filter_nearest, repeat_disable;
uniform ivec2 vat_walk_vfcount;

uniform sampler2D albedo_texture : source_color;

uniform bool is_outline = false;

#include "res://VertexAnimationTexture/VertexAnimationTexture.gdshaderinc"

void vertex() {
    VatSample s = get_vat_sample(
        vat_walk_position,
        vat_walk_normal,
        vat_walk_vfcount.y,   // frame_count
        vat_walk_vfcount.x,   // vertex_count
        UV2.x,
        TIME * 6.0
    );

    VERTEX = s.position;
    NORMAL = s.normal;
}

void fragment() {
	if (is_outline)
		ALBEDO = vec3(0);
	else
		ALBEDO = texture(albedo_texture, UV).rgb;
}