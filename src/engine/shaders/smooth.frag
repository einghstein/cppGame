// Noise removal, part 2: blend each pixel with neighbours lying on the same flat surface.
// Runs a few times with growing uStep.

layout(location = 0) out vec4 outLight;

uniform sampler2D uLight, uSurface;
uniform int uStep;

float brightness(vec3 c) { return dot(c, vec3(0.3, 0.6, 0.1)); }

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec4 center = texelFetch(uLight, pixel, 0), surface = texelFetch(uSurface, pixel, 0);
    outLight = center;
    if (surface.w < 0.0)
        return;

    vec3 p = cameraRay(uView, gl_FragCoord.xy) * surface.w;
    float centerBrightness = brightness(center.rgb);
    float tolerance = (0.15 + 4.0 / center.a) * (centerBrightness + 0.05); // trust old pixels more
    vec3 sum = center.rgb;
    float weights = 1.0;
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x)
        {
            ivec2 q = pixel + ivec2(x, y) * uStep;
            if ((x == 0 && y == 0) || any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, uSize)))
                continue;
            vec4 other = texelFetch(uSurface, q, 0);
            if (other.w < 0.0 || dot(other.xyz, surface.xyz) < 0.95)
                continue;
            vec3 otherPoint = cameraRay(uView, vec2(q) + 0.5) * other.w;
            vec3 light = texelFetch(uLight, q, 0).rgb;
            float weight = exp(-0.25 * float(x * x + y * y)
                               - abs(dot(otherPoint - p, surface.xyz)) / (0.01 + 0.001 * surface.w)
                               - abs(brightness(light) - centerBrightness) / tolerance);
            sum += light * weight;
            weights += weight;
        }
    outLight = vec4(sum / weights, center.a);
}
