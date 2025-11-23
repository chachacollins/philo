#version 330 core
in vec3 ourColor;
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D ourTexture;
void main()
{
    float gray = texture(ourTexture, TexCoord).r;
    FragColor = vec4(gray, gray, gray, 1.0);    
}
