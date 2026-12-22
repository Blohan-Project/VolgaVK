#version 450
layout(location=0) in vec3 pos;
layout(location=1) in vec2 uv;
layout(location=0) out vec2 tex;
layout(location=1) out float light;
layout(push_constant) uniform Push{vec4 p;}pc;
void main(){
 vec4 p=pc.p;
 tex=uv;
 if(p.w>1.5){
   gl_Position=vec4(pos.xy*vec2(.3515625,.4140625)+p.xy,p.z,1);
   light=1.;
 }else if(p.w<0.5){
  gl_Position=vec4(pos.xy,p.z,1);
  light=p.y;
 }else{
  float c=cos(p.x),s=sin(p.x),a=cos(p.y),b=sin(p.y);
  mat3 R=mat3(1,0,0,0,a,b,0,-b,a)*mat3(c,0,-s,0,1,0,s,0,c);
  vec3 v=R*pos;
  float z=v.z+4.7;
  gl_Position=vec4(v.xy*2.05,z*1.1-1.1,z);
  int k=gl_VertexIndex/4;
  vec3 normal=vec3(0);normal[k/2]=k%2==0?-1:1;
  light=.32+.68*max(0.,dot(R*normal,normalize(vec3(.45,-.7,-1.))));
 }
}
