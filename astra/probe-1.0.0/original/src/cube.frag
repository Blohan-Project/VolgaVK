#version 450
layout(location=0) in vec2 tex;
layout(location=1) in float light;
layout(binding=0) uniform sampler2D img;
layout(location=0) out vec4 col;
layout(push_constant) uniform Push{vec4 p;}pc;
void main(){vec4 x=texture(img,pc.p.w==0. && pc.p.x==2. ? gl_FragCoord.xy/256. : tex);if(pc.p.w>1.5){
  vec3 n=normalize(vec3(tex*2.-1.,.75));
  float f=clamp(dot(n,vec3(.4,-.3,.8)),0.,1.);
  vec3 t=texture(img,vec2(1.)-tex).rgb;
  if(pc.p.w>2.5 && tex.x+tex.y<.48)discard;
  col=vec4(mix(t,x.rgb,f)*(.35+.65*f*f),pc.p.w>2.5?.43:1.);
  return;
 }if(pc.p.w==0. && pc.p.x==1.)x.rg=x.rg*.5+.5;col=vec4(x.rgb*light,x.a);}
