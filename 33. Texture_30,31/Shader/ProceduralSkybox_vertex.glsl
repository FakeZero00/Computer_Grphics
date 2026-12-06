#version 330 core
layout (location = 0) in vec3 aPos;

out vec3 vDir;

uniform mat4 view;
uniform mat4 proj;

void main()
{
    vDir = aPos;
    // 카메라의 위치 이동은 무시하고 회전만 반영
    mat4 rotView = mat4(mat3(view));
    vec4 pos = proj * rotView * vec4(aPos, 1.0);
    // 원근 나눗셈(z / w) 후 깊이가 항상 1.0(가장 먼 평면)이 되도록 설정
    gl_Position = pos.xyww;
}