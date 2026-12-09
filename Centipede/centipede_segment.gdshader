shader_type spatial;

uniform sampler2D vat_positions : filter_nearest, repeat_disable;
uniform sampler2D vat_normals : filter_nearest, repeat_disable;
uniform ivec2 vat_vertex_frame_count;

uniform sampler2D albedo_texture : source_color;

#include "res://VertexAnimationTexture/VertexAnimationTexture.gdshaderinc"

void vertex() {
    ivec2 size = textureSize(vat_positions, 0);

    VatSample s = get_vat_sample(
        vat_positions,
        vat_normals,
        vat_vertex_frame_count.y,   // frame_count
        vat_vertex_frame_count.x,   // vertex_count
        UV2.x,
        INSTANCE_CUSTOM.x
    );

    VERTEX = s.position;
    NORMAL = s.normal;
}

void fragment() {
    ALBEDO = texture(albedo_texture, UV).rgb;
}