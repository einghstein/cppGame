// Noise removal, part 1: average this frame's soft light with earlier frames, by finding where
// each surface point was on screen last time.

layout(location = 0) out vec4 outLight; // light, number of frames averaged

uniform sampler2D uLight, uSurface, uPrevLight, uPrevSurface;

const float MaxFrames = 40.0;

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec4 surface = texelFetch(uSurface, pixel, 0);
    vec3 light = min(texelFetch(uLight, pixel, 0).rgb, vec3(20.0));
    outLight = vec4(light, 1);
    if (surface.w < 0.0)
        return;

    vec3 p = uEye + cameraRay(uView, gl_FragCoord.xy) * surface.w;
    vec3 seen = (p - uPrevEye) * uPrevView;
    if (seen.z <= 0.0)
        return;
    vec2 before = (seen.xy / seen.z / uLens * 0.5 + 0.5) * vec2(uPrevSize) - 0.5;
    vec2 part = fract(before);

    vec4 history = vec4(0);
    float weights = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        ivec2 corner = ivec2(i & 1, i >> 1), q = ivec2(floor(before)) + corner;
        if (any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, uPrevSize)))
            continue;
        vec4 old = texelFetch(uPrevSurface, q, 0);
        vec3 oldPoint = uPrevEye + cameraRay(uPrevView, vec2(q) + 0.5, uPrevSize) * old.w;
        bool sameSurface = old.w > 0.0 && dot(old.xyz, surface.xyz) > 0.9
                        && abs(dot(oldPoint - p, surface.xyz)) < 0.02 + 0.002 * surface.w;
        vec2 near = mix(1.0 - part, part, vec2(corner));
        float weight = sameSurface ? near.x * near.y + 1e-4 : 0.0;
        history += texelFetch(uPrevLight, q, 0) * weight;
        weights += weight;
    }
    if (weights < 1e-3)
        return;
    history /= weights;
    float frames = min(history.a + 1.0, MaxFrames);
    outLight = vec4(mix(history.rgb, light, 1.0 / frames), frames);
}
