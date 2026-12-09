shader_type spatial;

uniform sampler2D vat_positions : filter_nearest, repeat_disable;
uniform sampler2D vat_normals : filter_nearest, repeat_disable;
uniform sampler2D albedo_texture : source_color;

struct VatSample {
    vec3 position;
    vec3 normal;
};

VatSample get_vat_sample(
        sampler2D positions,
        sampler2D normals,
        int frame_count,
        int vertex_count,
        float vertex,
        float time) {
    float frame_f = fract(time) * float(frame_count);
    int frame_a = min(int(frame_f), frame_count - 1);
    int frame_b = (frame_a + 1) % frame_count;
    float blend = fract(frame_f);

    int x = min(int(vertex * float(vertex_count)), vertex_count - 1);
    ivec2 px_a = ivec2(x, frame_a);
    ivec2 px_b = ivec2(x, frame_b);

    VatSample s;
    s.position = mix(texelFetch(positions, px_a, 0).xyz, texelFetch(positions, px_b, 0).xyz, blend);
    s.normal = mix(texelFetch(normals, px_a, 0).xyz, texelFetch(normals, px_b, 0).xyz, blend);
    return s;
}

void vertex() {
    ivec2 size = textureSize(vat_positions, 0);

    VatSample s = get_vat_sample(
        vat_positions,
        vat_normals,
        size.y,   // frame_count
        size.x,   // vertex_count
        UV2.x,
        INSTANCE_CUSTOM.x
    );

    VERTEX = s.position;
    NORMAL = s.normal;
}

void fragment() {
    ALBEDO = texture(albedo_texture, UV).rgb;
}