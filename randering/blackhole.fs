#version 330

// black hole shader
// every pixel: trace a light ray backwards from the camera, then pick a color
// units: r_s = 1 (event horizon radius is 1)

uniform vec2 uRes;      // window size in pixels
uniform float uR;       // camera distance from the center
uniform float uEl;      // camera height angle
uniform float uTime;    // seconds
uniform float uYaw;     // how much the view is turned sideways
uniform float uPhi;     // angle of the camera around the black hole

out vec4 outColor;

const float DISK_IN  = 3.0;
const float DISK_OUT = 12.0;
const int   MAX_STEPS = 420;

// ---- random / noise ----

float hash(vec3 p)
{
    p = fract(p * 0.3183099 + 0.1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float noise(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);

    float a = mix(hash(i),                    hash(i + vec3(1, 0, 0)), f.x);
    float b = mix(hash(i + vec3(0, 1, 0)),    hash(i + vec3(1, 1, 0)), f.x);
    float c = mix(hash(i + vec3(0, 0, 1)),    hash(i + vec3(1, 0, 1)), f.x);
    float d = mix(hash(i + vec3(0, 1, 1)),    hash(i + vec3(1, 1, 1)), f.x);

    return mix(mix(a, b, f.y), mix(c, d, f.y), f.z);
}

// ---- background (stars + faint milky way) ----

vec3 background(vec3 dir)
{
    vec3 color = vec3(0.006, 0.008, 0.016);

    // milky way band
    vec3 bandAxis = normalize(vec3(0.25, 1.0, 0.35));
    float t = dot(dir, bandAxis) * 3.2;
    float band = exp(-t * t);
    float cloud = 0.55 * noise(dir * 3.0) + 0.45 * noise(dir * 9.0);
    color += band * cloud * vec3(0.13, 0.095, 0.085);
    color += cloud * vec3(0.012, 0.02, 0.05);

    // stars
    vec3 p = dir * 105.0;
    vec3 cell = floor(p);
    vec3 local = fract(p) - 0.5;
    if (hash(cell) > 0.965)
    {
        float glow = exp(-dot(local, local) * 42.0);
        float bright = 0.35 + 1.1 * hash(cell + 3.0);
        vec3 tint = mix(vec3(1.0, 0.85, 0.7), vec3(0.7, 0.8, 1.0), hash(cell + 9.0));
        color += glow * bright * tint;
    }

    return color;
}

// ---- light bending ----
// photon acceleration toward the center, h2 = (angular momentum)^2
vec3 bend(vec3 pos, float h2)
{
    float r2 = dot(pos, pos);
    float r = sqrt(r2);
    return -1.5 * h2 * pos / (r2 * r2 * r);
}

// ---- accretion disk color at a hit point ----
// hit    : where the ray crossed the disk plane
// rayDir : direction the ray is traveling there
vec3 diskColor(vec3 hit, vec3 rayDir, out float alpha)
{
    float rr = length(hit.xz);

    // temperature falls with radius
    float temp = pow(DISK_IN / rr, 0.75);

    // gas orbit speed -> doppler beaming + gravitational redshift
    float orbit = sqrt(0.5 / (rr - 1.0));
    vec3 gasDir = vec3(-hit.z, 0.0, hit.x) / rr;
    float cosA = dot(gasDir, -normalize(rayDir));
    float shift = sqrt(max(1.0 - 1.0 / rr, 0.001)) * sqrt(1.0 - orbit * orbit) / (1.0 - orbit * cosA);
    float seenTemp = temp * shift;
    float brightness = pow(seenTemp, 4.0) * 5.5;

    // streaky texture, inner gas spins faster
    float angle = atan(hit.z, hit.x) - uTime * 0.55 * pow(rr, -1.5);
    float cs = cos(angle);
    float sn = sin(angle);
    float n = 0.55 * noise(vec3(rr * 26.0, cs * 3.0, sn * 3.0))
            + 0.30 * noise(vec3(rr * 9.0,  cs * 5.0, sn * 5.0))
            + 0.15 * noise(vec3(rr * 64.0, cs * 2.0, sn * 2.0));
    float streak = 0.3 + 1.35 * n;

    // orange when cool, almost white when hot
    vec3 tint = mix(vec3(1.0, 0.5, 0.22), vec3(1.0, 0.94, 0.84), clamp(seenTemp * 0.9, 0.0, 1.0));

    // soft edges
    alpha = smoothstep(DISK_IN, 3.35, rr) * (1.0 - smoothstep(8.0, DISK_OUT, rr)) * 0.92;

    return brightness * streak * tint;
}

void main()
{
    // screen position, centered, y from -0.5 to 0.5
    vec2 uv = (gl_FragCoord.xy - 0.5 * uRes) / uRes.y;

    // camera
    vec3 camPos = uR * vec3(cos(uEl) * cos(uPhi), sin(uEl), cos(uEl) * sin(uPhi));
    vec3 forward = normalize(-camPos);
    vec3 right = normalize(cross(forward, vec3(0, 1, 0)));
    forward = normalize(forward * cos(uYaw) + right * sin(uYaw));
    right = normalize(cross(forward, vec3(0, 1, 0)));
    vec3 up = cross(right, forward);

    vec3 dir = normalize(forward + (uv.x * right + uv.y * up) * 0.8);
    vec3 pos = camPos;

    vec3 color = vec3(0.0);
    float see = 1.0;            // how much of the far scene is still visible
    bool escaped = false;
    float farLimit = max(40.0, uR * 1.6);

    // march the ray
    for (int i = 0; i < MAX_STEPS; i++)
    {
        float r = length(pos);

        if (r < 1.003) break;                              // fell into the hole
        if (r > farLimit && dot(pos, dir) > 0.0)           // flew away
        {
            escaped = true;
            break;
        }

        vec3 L = cross(pos, dir);
        float h2 = dot(L, L);

        float stepLen = (r > 4.0 ? 0.06 : 0.03) * r;

        vec3 a1 = bend(pos, h2);
        vec3 newPos = pos + dir * stepLen + 0.5 * a1 * stepLen * stepLen;
        vec3 a2 = bend(newPos, h2);
        vec3 newDir = dir + 0.5 * (a1 + a2) * stepLen;

        // did we cross the disk plane (y = 0)?
        if (pos.y * newPos.y < 0.0)
        {
            float t = pos.y / (pos.y - newPos.y);
            vec3 hit = mix(pos, newPos, t);
            float rr = length(hit.xz);

            if (rr > DISK_IN && rr < DISK_OUT)
            {
                float alpha;
                vec3 c = diskColor(hit, newDir, alpha);
                color += see * alpha * c;
                see *= 1.0 - alpha * 0.8;
            }
        }

        pos = newPos;
        dir = newDir;
    }

    if (escaped)
        color += see * background(normalize(dir)) * 0.9;

    // tone mapping + gamma so it is not too dark
    vec3 result = 1.0 - exp(-color * 0.9);
    result = pow(result, vec3(1.0 / 1.9));

    // vignette
    vec2 d = gl_FragCoord.xy / uRes - 0.5;
    result *= 1.0 - dot(d, d) * 0.9;

    outColor = vec4(result, 1.0);
}
