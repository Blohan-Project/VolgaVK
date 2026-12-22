#version 450
layout(location=0) in vec3 pos;
layout(set=0,binding=0) uniform Scene { vec4 params; } scene;
layout(location=0) out vec3 color;
void main(){
 float n=float(gl_InstanceIndex);
 float a=scene.params.x+0.23*n, b=.53+0.3*sin(a*.63);
 vec3 p=vec3(pos.x*cos(a)+pos.z*sin(a),pos.y,-pos.x*sin(a)+pos.z*cos(a));
 p=vec3(p.x,p.y*cos(b)-p.z*sin(b),p.y*sin(b)+p.z*cos(b));
 float aspect=scene.params.y;
 vec2 center=vec2((mod(n,7.)-3.)*.25,(floor(n/7.)-1.5)*.34);
 gl_Position=vec4(center+p.xy*vec2(min(1.,1./aspect),min(1.,aspect))*.13/(1.1+.19*p.z),.5+.12*p.z,1.);
 color=.16+.72*abs(p)*vec3(.5+.3*sin(n),.8,1.);
}
