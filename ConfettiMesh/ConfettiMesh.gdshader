shader_type spatial;
render_mode unshaded;

uniform sampler2D albedo;

uniform float radius = 1.0;

float ease_out_exp(float x, float k) {
    if (abs(k) < 0.0001) return x;
    return (1.0 - exp(-k * x)) / (1.0 - exp(-k));
}

void vertex() {
	vec3 origin = MODEL_MATRIX[3].xyz;
	
	float time = INSTANCE_CUSTOM.r;
	
	time = ease_out_exp(time, 15.0);
	
	vec3 center = ((radius + INSTANCE_CUSTOM.g) * time - 1.0) * NORMAL;
	
	UV.x += INSTANCE_CUSTOM.b;
	UV.y += INSTANCE_CUSTOM.a;
	
	VERTEX += center;
	
	float height = VERTEX.y + origin.y;
	
	float min_height = 0.05;
	
	if (height < min_height)
		VERTEX.y -= height - min_height;
	// Called for every vertex the material is visible on.
}

void fragment() {
	ALBEDO = texture(albedo, UV).rgb;
	// Called for every pixel the material is visible on.
}

//void light() {
//	// Called for every pixel for every light affecting the material.
//	// Uncomment to replace the default light processing function with this one.
//}
