#version 330 core

in vec2 TexCoord;
in vec4 VertexColor;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform bool uUseTexture;

void main() {
    // Rectangle plein (coordonnées UV sentinelles < -1.5)
    if (TexCoord.x < -1.5) {
        FragColor = VertexColor;
        return;
    }

    if (uUseTexture) {
        FragColor = texture(uTexture, TexCoord) * VertexColor;
        return;
    }

    // Cercle procédural (espace [-1, 1]) avec lissage adaptatif
    float dist = length(TexCoord);
    float aa = max(fwidth(dist), 0.005);
    float epaisseur = 0.05;

    float alpha_ext = 1.0 - smoothstep(1.0 - aa, 1.0, dist);
    float alpha_int = smoothstep(1.0 - epaisseur - aa, 1.0 - epaisseur, dist);
    float final_alpha = alpha_ext * alpha_int;

    if (final_alpha <= 0.001) discard;
    FragColor = vec4(VertexColor.rgb, VertexColor.a * final_alpha);
}