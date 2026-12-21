#version 450
layout(location=0) in vec2 tex;
layout(location=1) in float light;
layout(binding=0) uniform sampler2D img;
layout(location=0) out vec4 col;
layout(push_constant) uniform Push{vec4 p;}pc;
void main(){vec4 x=texture(img,tex);if(pc.p.w==0. && pc.p.x==1.)x.rg=x.rg*.5+.5;col=vec4(x.rgb*light,x.a);}
