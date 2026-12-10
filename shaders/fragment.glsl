#version 450 core
out vec4 FragColor;  
in vec2 texCord;
in vec3 normal;
in vec3 worldPos;
in float D;
flat in int texID;
uniform sampler2DArray textures;
uniform vec3 sunPos;

void main(){
    vec3 toSun = normalize(100000 * sunPos - worldPos);
    float k = dot(normal, toSun);
    if(k < 0) k = 0;
    vec4 preColor = (0.5 + 0.5 * k) * texture(textures, vec3(texCord, texID));
    float DM = D / 1000.0;
    if(DM > 1.0) DM = 1.0;
    FragColor = vec4(pow(preColor.r, 1.1), pow(preColor.g, 1.1), pow(preColor.b, 1.1), 1.0 - DM);
}