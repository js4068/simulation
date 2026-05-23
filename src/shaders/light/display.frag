#version 430 core
uniform sampler2D tex;
out vec4 fragColor;
uniform vec2 resolution;

void main()
{
    vec2 uv = gl_FragCoord.xy / resolution;
    float height = texture(tex, uv).r;
    float mass = texture(tex, uv).b;
    float massBrightness = (1.0f - (1.0f / mass)) * 0.75f;
    float grey = clamp(max(height, massBrightness), 0.0, 1.0);
    fragColor = vec4(grey, grey, grey, 1.0);
}