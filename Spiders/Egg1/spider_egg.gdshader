shader_type spatial;

instance uniform vec4 color: source_color = vec4(0.525, 0.847, 0.969, 1.0);
uniform sampler2D flash : filter_nearest;
instance uniform float flash_start;

varying vec3 model_pos;
void vertex() {
	// Called for every vertex the material is visible on.
    model_pos = VERTEX;
}

void fragment() {
	// Called for every pixel the material is visible on.
	float flash_fac = texture(flash, vec2(flash_start + 20.0 * TIME / 128.0, 0)).x;
	
	if (flash_fac > 0.5)
	{
		EMISSION = color.rgb;
	}
	else {
		EMISSION = clamp(-model_pos.y * 0.8 * abs(NORMAL.y), 0, 1) * color.rgb;
	}
	ALBEDO = color.rgb;
	//SPECULAR = 1.0;
	ROUGHNESS = 0.35;
	METALLIC = 0.4;
}

//void light() {
//	// Called for every pixel for every light affecting the material.
//	// Uncomment to replace the default light processing function with this one.
//}
