#version 450 core
layout (location = 0) in vec3 aPos;
uniform vec3 globalPos;
uniform vec3 localPos;
uniform mat4 model; 
uniform mat4 view; 
uniform mat4 projection; 
uniform float timeK;
void main(){
    gl_Position = projection * view * model * vec4(16 * globalPos + localPos + aPos * timeK + vec3(0.5), 1.0f);
}