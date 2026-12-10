#version 450 core
layout (location = 0) in vec3 aPos;
uniform mat4 model; 
uniform mat4 view; 
uniform mat4 projection; 
out vec3 worldPos;
void main(){
    vec3 pos = aPos * 512.0 * pow(2, 5);
    pos.y = 27.8;
    gl_Position = projection * view * model * vec4(pos, 1.0f);
    worldPos = pos;
}