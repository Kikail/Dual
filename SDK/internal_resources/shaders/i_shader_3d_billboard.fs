#version 330 core

uniform sampler2D texture_diffuse;
uniform vec4 uColor;

in vec2 TexCoord;
out vec4 FragColor;

void main()
{
    vec4 texColor = texture(texture_diffuse, TexCoord);

    // Luminosité du pixel : noir = 0, blanc = 1
    float luminance = dot(texColor.rgb, vec3(0.299, 0.587, 0.114));
    float alpha = luminance * texColor.a * uColor.a;

    if (alpha < 0.01)
        discard;

    FragColor = vec4(uColor.rgb, alpha);
}