#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D u_scene;
uniform vec2 u_texel;       // 1 / low-res scene size
uniform float u_sharpness;  // 0 = plain bilinear upscale, 0..1 RCAS-lite peaking (bilinear path only)
uniform int u_bicubic;      // 1 = Catmull-Rom bicubic reconstruction, 0 = bilinear
uniform vec2 u_temperature; // cold and heat strengths in [0, 1]
uniform float u_temperatureTime; // gameplay seconds modulo 20

// Catmull-Rom weights for the four neighbours at offsets -1, 0, 1, 2 along one
// axis; t is the fractional texel position in [0, 1). The spline interpolates
// the sample position through the four surrounding texels, which keeps slanted
// world edges from turning into a staircase when the world pass rendered below
// native resolution.
vec4 crWeights(float t) {
    float t2 = t * t;
    float t3 = t2 * t;
    return vec4(
        0.5 * (-t3 + 2.0 * t2 - t),
        0.5 * (3.0 * t3 - 5.0 * t2 + 2.0),
        0.5 * (-3.0 * t3 + 4.0 * t2 + t),
        0.5 * (t3 - t2));
}

// Separable 4x4 Catmull-Rom (16 texture fetches). Provides true bicubic
// reconstruction without the ringing of a naive 4x4 box filter.
vec3 sampleBicubic(vec2 uv) {
    vec2 p = uv / u_texel;
    vec2 base = floor(p - 0.5) + 0.5;
    vec2 f = p - base;
    vec4 wx = crWeights(f.x);
    vec4 wy = crWeights(f.y);
    vec2 rowStart = (base - 1.0) * u_texel;

    vec3 col = vec3(0.0);
    for (int j = 0; j < 4; ++j) {
        vec3 row = vec3(0.0);
        for (int i = 0; i < 4; ++i) {
            vec2 offset = vec2(float(i - 1), float(j - 1)) * u_texel;
            row += texture(u_scene, rowStart + offset).rgb * wx[i];
        }
        col += row * wy[j];
    }
    return col;
}

vec3 sampleScene(vec2 uv) {
    vec3 color;
    if (u_bicubic == 1) {
        color = sampleBicubic(uv);
    } else {
        color = texture(u_scene, uv).rgb;
        if (u_sharpness > 0.001) {
            // 4-tap cross around the center texel, clamped to the neighbour box
            // so the peaking can never ring past a real edge in the low-res
            // image. This is the Low-tier path: cheap, with a light sharpening.
            vec3 north = texture(u_scene, uv + vec2(0.0, u_texel.y)).rgb;
            vec3 south = texture(u_scene, uv - vec2(0.0, u_texel.y)).rgb;
            vec3 east  = texture(u_scene, uv + vec2(u_texel.x, 0.0)).rgb;
            vec3 west  = texture(u_scene, uv - vec2(u_texel.x, 0.0)).rgb;
            vec3 lobe = north + south + east + west;
            vec3 boxMin = min(min(north, south), min(east, west));
            vec3 boxMax = max(max(north, south), max(east, west));
            color = clamp(
                color + (color - lobe * 0.25) * u_sharpness * 0.6,
                boxMin,
                boxMax);
        }
    }

    return color;
}

float frostSeed(float cell) {
    float n = fract(cell * 0.1031);
    n *= n + 33.33;
    return fract(n * (n + n));
}

float frostNoise(vec2 point) {
    vec2 cell = floor(point);
    vec2 t = fract(point);
    t = t * t * (3.0 - 2.0 * t);
    float seed = dot(cell, vec2(3.17, 67.41));
    return mix(mix(frostSeed(seed), frostSeed(seed + 3.17), t.x),
        mix(frostSeed(seed + 67.41), frostSeed(seed + 70.58), t.x), t.y);
}

// The clear faces transmit the scene. The central ridge and one beveled
// edge catch more light than the rest of the crystal.
vec3 iceBlade(vec2 point, vec2 axis, float reach, float halfWidth, float aa) {
    float along = dot(point, axis);
    float across = dot(point, vec2(axis.y, -axis.x));
    float taper = min(1.0, (reach - along) / (0.52 * reach));
    float side = abs(across) - halfWidth * taper;
    float outline = max(side, max(-along, along - reach));
    float body = 1.0 - smoothstep(-aa, aa, outline);
    float ridge = 1.0 - smoothstep(aa * 0.15, aa * 1.3, abs(across));
    float bevel = (1.0 - smoothstep(aa * 0.3, aa * 1.8, abs(side)))
        * smoothstep(-aa, aa, across);
    float face = smoothstep(-aa, aa, across);
    return body * vec3(1.0, max(ridge * 0.85, bevel), face);
}

vec3 iceDendrite(vec2 point, float reach, float halfWidth, float tilt, float seed, float aa) {
    vec2 axis = normalize(vec2(tilt, 1.0));
    vec2 flank = vec2(axis.y, -axis.x);
    vec2 left = axis * 0.5 - flank * 0.866;
    vec2 right = axis * 0.5 + flank * 0.866;
    vec3 crystal = iceBlade(point, axis, reach, halfWidth, aa);
    for (int i = 0; i < 3; ++i) {
        float row = float(i);
        float node = (0.22 + 0.20 * row + 0.07 * frostSeed(seed + row * 13.1)) * reach;
        float span = reach * (0.43 - 0.095 * row);
        float leftGrowth = frostSeed(seed + row * 11.0);
        float rightGrowth = frostSeed(seed + row * 7.3 + 31.0);
        if (leftGrowth > 0.16) {
            crystal = max(crystal, iceBlade(point - axis * node, left,
                span * mix(0.60, 1.0, leftGrowth), halfWidth * 0.44, aa));
        }
        if (rightGrowth > 0.16) {
            crystal = max(crystal, iceBlade(point - axis * (node + reach * 0.05), right,
                span * mix(0.55, 1.0, rightGrowth), halfWidth * 0.38, aa));
        }
    }
    return crystal;
}

// Sample the neighbouring roots too so an offshoot can cross a cell boundary.
vec3 frostEdge(vec2 point, float band, float seed, float aa) {
    const float spacing = 0.061;
    float cell = floor(point.x / spacing);
    vec3 crystals = vec3(0.0);
    for (int i = -2; i <= 2; ++i) {
        float root = cell + float(i);
        float key = root + seed;
        float size = frostSeed(key + 23.4);
        float cluster = frostNoise(vec2(root * 0.19, seed));
        float x = (root + mix(0.12, 0.88, frostSeed(key))) * spacing;
        float reach = band * mix(0.18, 1.0, size) * mix(0.55, 1.0, cluster);
        vec2 local = point - vec2(x, 0.0);
        if (point.y <= reach + aa && abs(local.x) <= reach * 0.62 + aa) {
            float tilt = (frostSeed(key + 57.6) - 0.5) * 0.75;
            float width = mix(0.0018, 0.0060, size);
            crystals = max(crystals, iceDendrite(local, reach, width, tilt, key, aa));
        }
    }
    return crystals;
}

void main() {
    vec2 uv = vTexCoord;
    float cold = u_temperature.x;
    float heat = u_temperature.y;
    vec3 frostColor = vec3(0.83, 0.93, 1.0);
    float frostAmount = 0.0;
    float dimming = 0.0;

    if (cold > 0.0 || heat > 0.0) {
        // Use full framebuffer UVs and square screen units so the mask starts
        // at the outer screen edges and crystals keep their proportions.
        vec2 screenPixel = abs(vec2(dFdx(vTexCoord.x), dFdy(vTexCoord.y)));
        vec2 screenSize = 1.0 / screenPixel;
        float shortSpan = max(min(screenSize.x, screenSize.y), 1.0);
        vec2 extent = screenSize / shortSpan;
        vec2 point = uv * extent;
        vec2 edges = min(point, extent - point);
        float edge = min(edges.x, edges.y);
        if (heat > 0.0) {
            float phase = u_temperatureTime * 0.314159265;
            float rising = sin(point.y * 48.0 - phase * 9.0 + sin(point.x * 9.0));
            float rolling = sin(point.y * 22.0 + point.x * 19.0 - phase * 5.0);
            float lift = sin(point.y * 31.0 - point.x * 25.0 - phase * 11.0);
            float edgeFade = smoothstep(0.0, 0.025, edge);
            vec2 drift = vec2(0.68 * rising + 0.32 * rolling, 0.27 * lift);
            uv += drift * (0.0065 * heat * edgeFade) / extent;

            vec2 rim = 1.0 - smoothstep(vec2(0.0), vec2(0.10 + 0.20 * heat), edges);
            dimming = 0.34 * heat * (1.0 - (1.0 - 0.72 * rim.x) * (1.0 - 0.72 * rim.y));
        }
        if (cold > 0.0) {
            frostAmount = 0.085 * cold;
            float band = 0.017 + 0.139 * cold;
            float aa = 0.75 / shortSpan;
            if (edge < band + aa) {
                vec3 crystals = vec3(0.0);
                if (point.x < band + aa)
                    crystals = max(crystals, frostEdge(point.yx, band, 11.0, aa));
                if (extent.x - point.x < band + aa)
                    crystals = max(crystals, frostEdge(vec2(point.y, extent.x - point.x), band, 49.0, aa));
                if (point.y < band + aa)
                    crystals = max(crystals, frostEdge(point, band, 83.0, aa));
                if (extent.y - point.y < band + aa)
                    crystals = max(crystals, frostEdge(vec2(point.x, extent.y - point.y), band, 137.0, aa));

                float mottling = frostNoise(point * 55.0);
                float grains = frostNoise(point * 210.0 + 13.0);
                float rime = 1.0 - smoothstep(0.0, band * mix(0.23, 0.53, mottling), edge);
                float haze = 1.0 - smoothstep(0.0, band, edge);
                float glint = crystals.y * mix(0.45, 1.0, grains);
                frostAmount += cold * (0.10 * haze + rime * mix(0.09, 0.40, grains)
                    + 0.17 * crystals.x + 0.11 * crystals.z + 0.40 * glint);
                frostColor = mix(vec3(0.72, 0.86, 0.98), vec3(0.98, 0.99, 1.0),
                    max(glint, rime * grains));
                vec2 glassNormal = vec2(crystals.z - 0.5, mottling - 0.5);
                float rimFade = smoothstep(0.0, 0.008, edge);
                uv += glassNormal * (0.009 * cold * crystals.x * rimFade) / extent;
            }
        }
    }
    // The world has already been tone mapped. Blend frost with the sampled
    // scene and keep the base contrast through the centre of the viewport.
    vec3 color = mix(sampleScene(uv) * (1.0 - dimming), frostColor, clamp(frostAmount, 0.0, 1.0));
    FragColor = vec4(color, 1.0);
}
