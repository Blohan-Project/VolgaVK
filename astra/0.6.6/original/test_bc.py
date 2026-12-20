import pathlib,sys,tempfile,subprocess
s=pathlib.Path(sys.argv[1]).read_text()
c="""
#include <cassert>
#include <cstdint>
using uint=uint32_t;
struct uvec4 {
 uint x,y,z,w;
 uvec4(uint a,uint b,uint c,uint d):x(a),y(b),z(c),w(d){}
 uint operator[](int i) const {return i==0?x:i==1?y:i==2?z:w;}
};
"""
c+='\n'.join(x for x in s.splitlines() if x.startswith('#define BC_FMT_BC'))+'\n'
a=s.index('uint bc_bits(')
c+=s[a:s.index('\n}',a)+2]+'\n'
a=s.index('uint avk_color(')
c+=s[a:s.index('#endif',a)]
c+="""
int main(){
 // Red and green, plus midpoint and black. BC1 RGB vs cutout.
 uvec4 b(0xf80007e0,0xe4e4e4e4,0,0);
 for(int i=0;i<16;i++){
   auto p=avk_dxt(b,7,i), q=avk_dxt(b,8,i);
   assert(p.w==255 && q.w==(i%4==3?0:255));
   assert(p.x==(i%4==1?255:i%4==2?127:0));
   assert(p.y==(i%4==0?255:i%4==2?127:0));
   assert(p.z==0);
 }
 for(int i=0;i<16;i++){
   auto p=avk_dxt(uvec4(0x76543210,0xfedcba98,0xffff0000,0xffffffff),9,i);
   assert(p.w==17u*i && p.x==170 && p.y==170 && p.z==170);
 }
 for(uint a=0;a<256;a++)for(uint b=0;b<256;b++){
   uint64_t bits=a|(b<<8);
   for(int i=0;i<16;i++)bits|=uint64_t(i%8)<<(16+3*i);
   for(int i=0;i<16;i++){
     auto p=avk_dxt(uvec4(uint(bits),uint(bits>>32),0xf800,0),10,i);
     uint k=i%8,n=a>b?7:5;
     uint expect=k==0?a:k==1?b:k>n?(k==7?255:0):((n-(k-1))*a+(k-1)*b)/n;
     assert(p.w==expect && p.x==255 && p.y==0 && p.z==0);
   }
 }
}
"""
with tempfile.TemporaryDirectory() as d:
 subprocess.run(['g++','-O2','-std=c++17','-x','c++','-','-o',d+'/test'],input=c,text=True,check=True)
 subprocess.run([d+'/test'],check=True)
 print('BC1/2/3 scalar tests OK')
