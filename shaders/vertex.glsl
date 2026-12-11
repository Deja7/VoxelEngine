#version 450 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCord;
layout (location = 2) in uint data;

vec3 getNormal(int dir){
    if(dir == 0) return vec3(0.0, 0.0, -1.0);
    if(dir == 1) return vec3(1.0, 0.0, 0.0);
    if(dir == 2) return vec3(0.0, 0.0, 1.0);
    if(dir == 3) return vec3(-1.0, 0.0, 0.0);
    if(dir == 4) return vec3(0.0, -1.0, 0.0);
    if(dir == 5) return vec3(0.0, 1.0, 0.0);
    return vec3(0.0, 1.0, 0.0);
}

out vec3 worldPos;
out vec2 texCord;
out vec3 normal;
out float D;
flat out int texID;

uniform vec3 chunkOffset;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform int slod;
uniform vec3 center;

void main(){
    int tex = int(data & 511u);
    int sY = (int((data >> 9u) & 15u) + 1) * slod;
    int sX = (int((data >> 13u) & 15u) + 1) * slod;
    int direction = int((data >> 17u) & 7u);
    int dZ = int((data >> 20u) & 15u) * slod;
    int dY = int((data >> 24u) & 15u) * slod;
    int dX = int((data >> 28u) & 15u) * slod;

    vec3 S = aPos * vec3(float(sX), 0.0, float(sY));
    vec3 R = S;
    if(direction == 0){
        R = vec3(float(slod) - S.x, S.z, 0.0);
    }
    else if(direction == 1){
        R = vec3(float(slod), S.z, float(slod) - S.x);
    }
    else if(direction == 2){
        R = vec3(S.x, S.z, float(slod));
    }
    else if(direction == 3){
        R = vec3(0.0, S.z, S.x);
    }
    else if(direction == 5){
        R = vec3(float(slod) - S.x, float(slod), S.z);
    }
    R = R + vec3(float(dX), float(dY), float(dZ));
    vec3 world = R + 16.0 * chunkOffset;

    worldPos = world;
    D = pow(distance(center, world) / 50.0, 1.5);
    gl_Position = projection * view * model * vec4(world, 1.0);

    texCord = aTexCord * vec2(float(sX), float(sY));
    texID = tex;
    normal = getNormal(direction);
}
