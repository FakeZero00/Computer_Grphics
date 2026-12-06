#version 330 core
in vec3 vDir;
out vec4 FragColor;

uniform vec3 sunDir;              // Directional Light의 direction (광원이 비추는 방향)
uniform vec3 sunColor;            // 태양 빛 색상 (예: vec3(1.0, 0.95, 0.85))
uniform vec3 skyTint;             // 하늘 기본 색조 (예: vec3(0.5, 0.5, 0.5))
uniform vec3 groundColor;         // 지평선 아래 땅 색상 (예: vec3(0.37, 0.35, 0.34))
uniform float atmosphereThickness;// 대기 두께 (기본 1.0)
uniform float exposure;           // 전체 밝기 노출 (기본 1.3)
uniform float sunSize;            // 태양 크기 라디안 (기본 0.04)
uniform float sunConvergence;     // 태양 주변 빛 번짐 집중도 (기본 5.0)

void main()
{
    vec3 dir = normalize(vDir);
    vec3 toSun = normalize(-sunDir); // 픽셀에서 태양을 바라보는 방향

    // 1. 태양 고도(toSun.y)에 따른 낮/노을/밤 색조 계산
    float sunHeight = toSun.y;
    float dayFactor = clamp(sunHeight * 2.0 + 0.2, 0.0, 1.0);
    float sunsetFactor = clamp(1.0 - abs(sunHeight) * 3.0, 0.0, 1.0);

    vec3 zenithBase = vec3(0.18, 0.42, 0.82) * (skyTint * 2.0) * dayFactor;
    vec3 horizonDay = vec3(0.55, 0.72, 0.92) * (skyTint * 2.0) * dayFactor;
    vec3 horizonSunset = vec3(0.95, 0.42, 0.18) * sunsetFactor * atmosphereThickness;
    vec3 nightSky = vec3(0.02, 0.03, 0.06);

    vec3 horizonColor = max(horizonDay + horizonSunset, nightSky);
    vec3 zenithColor = max(zenithBase, nightSky);

    // 2. 시선 높이(dir.y)에 따른 하늘 그라데이션
    float up = max(dir.y, 0.0);
    float horizonBlend = pow(1.0 - up, mix(2.0, 6.0, clamp(atmosphereThickness * 0.5, 0.0, 1.0)));
    vec3 skyColor = mix(zenithColor, horizonColor, horizonBlend);

    // 3. 태양 주변 산란(Mie Halo) 및 태양 원반(Sun Disk)
    float cosTheta = max(dot(dir, toSun), 0.0);
    float mieHalo = pow(cosTheta, sunConvergence * 4.0) * 0.35 * atmosphereThickness;

    float angle = acos(clamp(dot(dir, toSun), -1.0, 1.0));
    float disk = 1.0 - smoothstep(sunSize * 0.85, sunSize * 1.15, angle);

    // 지평선 아래로 내려간 태양은 가림
    float aboveHorizon = smoothstep(-0.02, 0.03, dir.y);
    skyColor += sunColor * (mieHalo + disk * 4.0) * aboveHorizon * clamp(sunHeight + 0.3, 0.0, 1.0);

    // 4. 지평선 아래(dir.y < 0) 지면 색상 블렌딩
    float groundMask = smoothstep(0.0, -0.05, dir.y);
    vec3 finalColor = mix(skyColor, groundColor * max(dayFactor, 0.15), groundMask);

    FragColor = vec4(finalColor * exposure, 1.0);
}