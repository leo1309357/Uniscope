// Character sprite response. The atlas supplies albedo and coverage, and the
// batch supplies a posed sprite basis and a scene light sample at the feet.
vec3 shadeCharacter(vec3 albedo, float kind, float wetness, float emissive, float quality) {
    bool fabric = kind == kKindCharacterFabric;
    bool metal = kind == kKindCharacterMetal;
    float shade = clamp(vOccluded, 0.0, 1.0);
    float visibility = 1.0 - shade;
    float elevation = clamp(u_character_light.x, 0.0, 1.0) * 1.5707963;
    vec3 light = vec3(u_light_direction * cos(elevation), sin(elevation));

    // vTransition carries rotation cosine, sine, reflection and hit flash
    // for character sprites. Reflect after rotating, as the quad does.
    vec2 local = clamp(vLocal, -1.0, 1.0);
    float relief = metal ? 0.28 : 0.48;
    vec2 localNormal = local * vec2(relief * 0.55, relief);
    vec2 posedNormal = mat2(vTransition.x, vTransition.y, -vTransition.y, vTransition.x)
        * localNormal;
    posedNormal.x *= vTransition.z;
    vec3 normal = normalize(vec3(posedNormal, 1.0));
    float facing = dot(normal, light);
    float key = u_character_light.y;
    vec3 surface = albedo * vColor.rgb;
    surface *= 1.0 - wetness * (metal ? 0.05 : 0.14);

    // Tile-compatible ambient fill, weighted by the painted value to retain
    // dark features. The external caster sample applies once to every slot.
    vec3 sky = u_ambient_color * u_ambient_intensity;
    float albedoLuma = dot(albedo, vec3(0.2126, 0.7152, 0.0722));
    float directional = 1.0 + key * (max(facing, 0.0) - 0.60) * 0.34;
    vec3 color = surface * directional * visibility;
    color += sky * mix(0.28, 0.95, albedoLuma)
        * mix(1.0, visibility, kShadowAmbientRate);

    if (quality >= UNISCOPE_QUALITY_T1 && !metal) {
        // Weave is in the posed slot's coordinates, so it follows animation,
        // mirroring and camera zoom without reprojecting onto the figure.
        float detailStrength = clamp(vDetail.y, 0.0, 1.0);
        if (fabric && u_has_detail_map != 0 && vDetail.x > 0.0 && detailStrength > 0.0) {
            float layer = clamp(vMaterialParams.w, 0.0, max(float(u_detail_layers) - 1.0, 0.0));
            vec2 detailUv = (local * 0.5 + 0.5) * vDetail.x + vDetail.zw;
            float grain = texture(u_detail_texture, vec3(detailUv, layer)).r;
            color *= 1.0 + (grain - 0.5) * detailStrength * (1.0 - wetness * 0.65);
        }
        float transmission = max(-facing, 0.0) * (fabric ? 0.65 : 1.0);
        color += albedo * u_sssColor * transmission * u_sssStrength * key * visibility * 0.18;
    }

    if (quality >= UNISCOPE_QUALITY_T2 && key > 0.0) {
        vec3 halfVector = normalize(light + vec3(0.0, 0.0, 1.0));
        float power = mix(metal ? 24.0 : 12.0, 38.0, wetness);
        float gloss = mix(metal ? 0.24 : 0.04, 0.30, wetness);
        float specular = pow(max(dot(normal, halfVector), 0.0), power)
            * gloss * smoothstep(0.0, 0.35, facing);
        color += mix(vec3(1.0), albedo, metal ? 0.50 : 0.15) * specular * key * visibility;
    }

    color += albedo * emissive * 0.35;
    return mix(color, vec3(0.9), clamp(vTransition.w, 0.0, 1.0));
}
