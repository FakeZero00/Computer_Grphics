#version 330 core
in vec3 vDir;
out vec4 FragColor;

uniform samplerCube skybox;
uniform float exposure = 1.0;

void main()
{
    vec3 color = texture(skybox, normalize(vDir)).rgb;
    FragColor = vec4(color * exposure, 1.0);
}