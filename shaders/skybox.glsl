#version 450 core
out vec4 FragColor;
in vec2 pos;

uniform vec3 sun;
uniform vec3 front;
uniform float aspect;
uniform float fov;

void main(){
    vec3 right = normalize(cross(front, vec3(0.0, 1.0, 0.0)));
    vec3 rtop = -normalize(cross(front, right));
    float halfTan = tan(radians(fov * 0.5));
    vec2 plane = vec2(pos.x * halfTan * aspect, pos.y * halfTan);
    vec3 F = normalize(front + plane.y * rtop + plane.x * right);

    vec3 zenithColor = vec3(12.0 / 255.0, 6.0 / 255.0, 69.0 / 255.0);
    vec3 horizonColor = vec3(49.0 / 255.0, 184.0 / 255.0, 214.0 / 255.0);
    float skyT = clamp(F.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 skyColor = mix(horizonColor, zenithColor, skyT);

    float sunK = (dot(-sun, F) + 1.0) * 0.5;
    sunK = pow(sunK, 0.2);
    vec3 sunColor = mix(vec3(1.0, 1.0, 0.0), vec3(0.0), sunK);

    FragColor = vec4(skyColor + sunColor, 1.0);
}
