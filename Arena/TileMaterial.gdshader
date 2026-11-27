shader_type spatial;

uniform sampler2D albedo_texture : source_color, filter_nearest;
uniform sampler2D decal_texture : source_color, filter_nearest, hint_default_transparent;
uniform float decal_size;

uniform float reference_radius = 0.5;   // core size around the impact (m)
uniform float pulse_width = 1.0;        // Gaussian width of the single wavefront (m)
uniform float front_travel = 10.0;      // wavefront reaches ~10 m by the end
uniform float front_lead = 1.0;         // head start for the front so it exists from frame one (m)
uniform float damping = 0.3;            // spatial damping, e-folding per meter

uniform vec4 ripples[8];                // xy = origin (local XZ), z = start amplitude, w = age 0..1

// Returns vec3(height, dh/dx, dh/dz) for one ripple.
vec3 ripple_height_grad(vec2 xz, vec4 rp) {
    float age = rp.w;
    if (age >= 1.0 || rp.z == 0.0) {
        return vec3(0.0);
    }

    vec2 d = xz - rp.xy;
    float r = length(d);

    // Single wavefront: a pulse centered on the front radius.
    float front_r = front_travel * age + front_lead;
    float rr = max(r, reference_radius);

    // Spreading + spatial damping + temporal fade
    float fade = (1.0 - age) * (1.0 - age);
    float a = rp.z * sqrt(reference_radius / rr) * exp(-damping * (rr - reference_radius)) * fade;
    // da/dr (zero inside the clamped core)
    float da = (r > reference_radius) ? a * (-0.5 / rr - damping) : 0.0;

    // Single pulse: smooth bump centered at front_r, width = pulse_width
    float x = (r - front_r) / pulse_width;
    float pulse = exp(-x * x);                        // Gaussian bump
    float dpulse = -2.0 * x * pulse / pulse_width;    // d(pulse)/dr

    float h = a * pulse;
    float dh_dr = da * pulse + a * dpulse;

    // Radial derivative -> xz gradient
    vec2 dir = d / max(r, 1e-5);
    return vec3(h, dh_dr * dir);
}

void vertex() {
    vec2 xz = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xz;

    vec3 hg = vec3(0.0);
    for (int i = 0; i < 8; i++) {
        hg += ripple_height_grad(xz, ripples[i]);
    }

    // Height is in world units; instance scale is uniform tile_width
    VERTEX.y += hg.x / length(MODEL_MATRIX[1].xyz);

    // Slopes are unitless, and with uniform scale/no rotation the
    // local and world normal directions match
    NORMAL = normalize(NORMAL - vec3(hg.y, 0.0, hg.z));
}

void fragment() {
    vec3 world_pos = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
    vec2 duv = world_pos.xz / decal_size + 0.5;
    ALBEDO = texture(albedo_texture, UV).rgb;
    if (duv.x >= 0.0 && duv.x <= 1.0 && duv.y >= 0.0 && duv.y <= 1.0) {
        vec4 d = texture(decal_texture, duv);
        ALBEDO = mix(ALBEDO, d.rgb, d.a);
        EMISSION = d.rgb * d.a;
    }
}