shader_type spatial;

uniform sampler2D vat_positions : filter_nearest, repeat_disable;
uniform sampler2D vat_normals : filter_nearest, repeat_disable;
uniform sampler2D albedo_texture : source_color;

//instance uniform float time = 0.0;
 
void vertex() {
    //vec3 model_position = MODEL_MATRIX[3].xyz;
    
    float time = fract(TIME / 10.0);
    
    ivec2 size = textureSize(vat_positions, 0);
    float frame_f = fract(time) * float(size.y);
    int frame_a = min(int(frame_f), size.y - 1);
    int frame_b = (frame_a + 1) % size.y;
    float blend = fract(frame_f);
    
    int x = int(UV2.x * float(size.x));
    ivec2 px_a = ivec2(x, frame_a);
    ivec2 px_b = ivec2(x, frame_b);
    
    VERTEX = mix(texelFetch(vat_positions, px_a, 0).xyz, texelFetch(vat_positions, px_b, 0).xyz, blend);
    NORMAL = mix(texelFetch(vat_normals, px_a, 0).xyz, texelFetch(vat_normals, px_b, 0).xyz, blend);
}
void fragment() {
    ALBEDO = texture(albedo_texture, UV).rgb;
}
//void light() {
//    // Called for every pixel for every light affecting the material.
//    // Uncomment to replace the default light processing function with this one.
//}