#version 450
layout(location=0) out vec4 pixel;
layout(binding=0) uniform sampler2D tile;
const vec3 L=vec3(-.48,.8,.36);
vec3 sky(vec3 d){
 float y=clamp(d.y*1.7,0.,1.);
 float sun=length(d.xy-vec2(.48,.25));
 vec3 c=mix(vec3(1,.4,.24),vec3(.04,.06,.21),sqrt(y));
 c+=vec3(.65,.33,.12)*exp(-sun*7.);
 if(sun<.142 && (d.y>.24 || fract(d.y*39.)>.24)) c=vec3(1,.91,.59);
 return c;
}
void main(){
 vec2 p=(gl_FragCoord.xy-vec2(256,144))/245.;
 vec3 o=vec3(0,1.28,4.6),d=normalize(vec3(p.x,-p.y-.09,-1));
 vec3 c=sky(d);
 float t=d.y<0.?-o.y/d.y:10000.;
 vec3 floorpos=o+t*d;
 if(d.y<0.){
    vec3 pat=textureLod(tile,floorpos.xz*.48,0.).rgb;
    c=mix(pat,sky(reflect(d,vec3(0,1,0))),.16);
    c=mix(c,vec3(.95,.37,.28),smoothstep(6.,33.,t));
 }
 for(int i=-2;i<=2;i++){
    float r=i==0?1.:.58;
    vec3 center=vec3(float(i)*1.58,r,-abs(float(i))*.67);
    vec3 v=o-center;
    float b=dot(d,v), h=b*b-dot(v,v)+r*r;
    if(d.y<0. && abs(floorpos.y)<.001)
       c*=.40+.60*smoothstep(.0,r*1.45,length(floorpos.xz-center.xz+L.xz*r));
    if(h<0.)continue;
    float u=-b-sqrt(h);
    if(u<=0. || u>t)continue;
    t=u;
    vec3 n=normalize(v+d*t),refl=reflect(d,n);
    vec3 albedo=i==0?vec3(.035,.72,.73):(i<0?vec3(.49,.18,.93):vec3(1,.34,.11));
    float f=pow(1.-max(0.,dot(n,-d)),3.);
    c=albedo*(.13+.72*max(0.,dot(n,L)))+vec3(.03,.02,.06);
    c+=sky(refl)*(.16+f*.76)+vec3(.98,.85,.69)*pow(max(dot(refl,L),0.),50.);
    c+=vec3(.16,.26,.35)*smoothstep(.94,1.,dot(refl,normalize(vec3(.65,.5,-.32))));
 }
 pixel=vec4(c,1);
}
