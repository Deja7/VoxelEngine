#version 450 core
out vec4 FragColor;  
uniform float timeK;
uniform vec3 sunPos;
in vec3 worldPos;

float waveFunction(float deg, float k, float s, float div){
    return sin((cos(deg / 180.0 * 3.14) * worldPos.x + sin(deg) * worldPos.z) * k + s * timeK / 20.0) / div;
}

void main(){
    vec3 pos = worldPos;
    pos.y += timeK;
    vec3 toSun = normalize(100000 * sunPos - pos);
    float k = dot(vec3(0, 1.f, 0 ), toSun);
    if(k < 0) k = 0;
    k = 0.2;
    vec3 waterColorBase = vec3(0.05, 0.5, 1.0);
    vec3 waterColor = mix(waterColorBase, vec3(0.f, 0.f, 0.f), k);
    FragColor = vec4(waterColor, 0.4);
}