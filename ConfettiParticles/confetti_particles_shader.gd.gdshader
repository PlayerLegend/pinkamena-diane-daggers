shader_type particles;

float rand_from_seed(in uint seed) {
    int k;
    int s = int(seed);
    if (s == 0)
        s = 305420679;
    k = s / 127773;
    s = 16807 * (s - k * 127773) - 2836 * k;
    if (s < 0)
        s += 2147483647;
    seed = uint(s);
    return float(seed % uint(65536)) / 65535.0;
}

uint hash(uint x) {
    x = ((x >> uint(16)) ^ x) * uint(73244475);
    x = ((x >> uint(16)) ^ x) * uint(73244475);
    x = (x >> uint(16)) ^ x;
    return x;
}

mat3 random_rotation(float u1, float u2, float u3) {
    float a = sqrt(1.0 - u1);
    float b = sqrt(u1);
    float t1 = 6.28318530718 * u2;
    float t2 = 6.28318530718 * u3;
    // quaternion (x, y, z, w)
    float qx = a * sin(t1);
    float qy = a * cos(t1);
    float qz = b * sin(t2);
    float qw = b * cos(t2);

    return mat3(
        vec3(1.0 - 2.0 * (qy*qy + qz*qz), 2.0 * (qx*qy + qz*qw),       2.0 * (qx*qz - qy*qw)),
        vec3(2.0 * (qx*qy - qz*qw),       1.0 - 2.0 * (qx*qx + qz*qz), 2.0 * (qy*qz + qx*qw)),
        vec3(2.0 * (qx*qz + qy*qw),       2.0 * (qy*qz - qx*qw),       1.0 - 2.0 * (qx*qx + qy*qy))
    );
}

void start() {
	
	float spread = 6.0;

    uint seed1 = hash(NUMBER + uint(1) + RANDOM_SEED);
    uint seed2 = hash(NUMBER + uint(27) + RANDOM_SEED);
    uint seed3 = hash(NUMBER + uint(43) + RANDOM_SEED);
	
    uint seed4 = hash(NUMBER + uint(231) + RANDOM_SEED);
    uint seed5 = hash(NUMBER + uint(423) + RANDOM_SEED);
    uint seed6 = hash(NUMBER + uint(213) + RANDOM_SEED);

    VELOCITY = vec3(
        (rand_from_seed(seed1) - 0.5) * spread,
        rand_from_seed(seed2) * spread,
        (rand_from_seed(seed3) - 0.5) * spread
    );
	
	VELOCITY = normalize(VELOCITY) * spread;

    TRANSFORM = EMISSION_TRANSFORM;
	
    CUSTOM = vec4(
		0,0,0,
	 	LIFETIME); // y = age, w = lifetime
		
	uint seed7 = hash(NUMBER + uint(77)  + RANDOM_SEED);
	uint seed8 = hash(NUMBER + uint(177) + RANDOM_SEED);
	uint seed9 = hash(NUMBER + uint(277) + RANDOM_SEED);

	mat3 rot = random_rotation(
	    rand_from_seed(seed7),
	    rand_from_seed(seed8),
	    rand_from_seed(seed9)
	);

	mat3 basis = mat3(TRANSFORM[0].xyz, TRANSFORM[1].xyz, TRANSFORM[2].xyz);
	basis = rot * basis;
	TRANSFORM[0].xyz = basis[0];
	TRANSFORM[1].xyz = basis[1];
	TRANSFORM[2].xyz = basis[2];

	vec3 color = vec3(
		rand_from_seed(seed4),
		rand_from_seed(seed5),
		rand_from_seed(seed6)
	);
	COLOR = vec4(normalize(color) * 2.0, 1.0);
}

void process() {
    CUSTOM.y += DELTA;
    if (CUSTOM.y > CUSTOM.w) {
        ACTIVE = false;
    }
	
	float gravity = 5.0;
	float floor_y = 0.1;
	float damping = 8.0 * CUSTOM.y / (0.2 + CUSTOM.y);
	
	//vec3 acceleration = vec3(0, -1,0) * gravity - damping * VELOCITY;
    //VELOCITY += acceleration * DELTA;
	
    float k = 8.0 * CUSTOM.y / (0.2 + CUSTOM.y);
	float decay = exp(-k * DELTA);
    vec3 g = vec3(0.0, -gravity, 0.0);
    vec3 terminal = g / max(k, 0.0001);
    VELOCITY = terminal + (VELOCITY - terminal) * decay;

      // VELOCITY += acceleration * DELTA;
	
    TRANSFORM[3].xyz += VELOCITY * DELTA;

    if (TRANSFORM[3].y <= floor_y) {
        TRANSFORM[3].y = floor_y;
        VELOCITY = vec3(0.0);
    }
}
