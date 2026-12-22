#version 450
layout(binding=0) uniform samplerCube env;
layout(location=0) in vec2 uv;
layout(location=1) in float light;
layout(location=0) out vec4 col;
layout(push_constant) uniform Push{vec4 p;}pc;
void main(){
 vec3 N=vec3(0);N[int(pc.p.x)/2]=1.;
 vec3 dir=vec3(uv*.2-.1,0.05);
 dir[int(pc.p.x)/2]=(int(pc.p.x)%2==0)?-1.:1.;
 col=texture(env,reflect(dir,N))*vec4(vec3(light),1);
}
