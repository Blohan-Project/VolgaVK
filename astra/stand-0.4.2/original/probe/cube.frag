#version 450
layout(location=0) in vec3 color;
layout(location=0) out vec4 dst;
void main(){ dst=vec4(color,1.); }
