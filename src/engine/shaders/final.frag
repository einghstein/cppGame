// Puts the pieces together, smooths jagged edges and turns light into screen colours.

out vec4 outColor;

uniform sampler2D uAlbedo, uLight, uSharp;
uniform vec2 uWindow;
uniform float uExposure;

vec3 colorAt(vec2 uv)
{
    uv = clamp(uv * vec2(uSize), vec2(0.5), vec2(uSize) - 0.5) / vec2(textureSize(uAlbedo, 0)); // only a corner of the textures is used
    vec3 c = texture(uAlbedo, uv).rgb * texture(uLight, uv).rgb + texture(uSharp, uv).rgb;
    c *= uExposure;
    c = c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14); // filmic curve: bright areas roll off softly
    return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
}
float brightness(vec3 c) { return dot(c, vec3(0.3, 0.6, 0.1)); }

void main()
{
    // Compact FXAA: blur along edges, never across them.
    vec2 uv = gl_FragCoord.xy / uWindow, px = 1.0 / vec2(uSize);
    vec3 center = colorAt(uv);
    float m = brightness(center);
    float nw = brightness(colorAt(uv + px * vec2(-0.5, 0.5))), ne = brightness(colorAt(uv + px * vec2(0.5, 0.5)));
    float sw = brightness(colorAt(uv + px * vec2(-0.5, -0.5))), se = brightness(colorAt(uv + px * vec2(0.5, -0.5)));
    float low = min(m, min(min(nw, ne), min(sw, se))), high = max(m, max(max(nw, ne), max(sw, se)));
    if (high - low > max(0.04, high * 0.12))
    {
        vec2 along = vec2(sw + se - nw - ne, nw + sw - ne - se);
        along = clamp(along / (min(abs(along.x), abs(along.y)) + 0.03), -6.0, 6.0) * px;
        vec3 close = 0.5 * (colorAt(uv - along / 6.0) + colorAt(uv + along / 6.0));
        vec3 wide = 0.5 * close + 0.25 * (colorAt(uv - along * 0.5) + colorAt(uv + along * 0.5));
        float b = brightness(wide);
        center = b < low || b > high ? close : wide;
    }
    outColor = vec4(center, 1);
}
