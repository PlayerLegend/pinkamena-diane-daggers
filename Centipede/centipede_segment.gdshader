shader_type spatial;

uniform sampler2D vat_fly_position : filter_nearest, repeat_disable;
uniform sampler2D vat_fly_normal : filter_nearest, repeat_disable;
uniform ivec2 vat_fly_vfcount;

uniform sampler2D albedo_texture : source_color;

#include "res://VertexAnimationTexture/VertexAnimationTexture.gdshaderinc"

void vertex() {
    VatSample s = get_vat_sample(
        vat_fly_position,
        vat_fly_normal,
        vat_fly_vfcount.y,   // frame_count
        vat_fly_vfcount.x,   // vertex_count
        UV2.x,
        INSTANCE_CUSTOM.x
    );

    VERTEX = s.position;
    NORMAL = s.normal;
}

void fragment() {
    ALBEDO = texture(albedo_texture, UV).rgb;
}