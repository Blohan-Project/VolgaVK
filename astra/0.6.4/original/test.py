import pathlib, subprocess,tempfile,sys
s=pathlib.Path(sys.argv[1]).read_text()
def fn(name):
 a=s.index('static int\n'+name+'(')
 return s[a:s.index('\n}',a)+2]
code="""#include <assert.h>
#include <errno.h>
#include <poll.h>
#include <unistd.h>
#include <stdint.h>
#include <pthread.h>
"""+fn('ks_fence_ready')+"""
int main(void) {
 int p[2];
 assert(pipe(p)==0);
 assert(ks_fence_ready(-1)==-EBADF);
 assert(ks_fence_ready(p[0])==0);
 assert(write(p[1],"a",1)==1);
 assert(ks_fence_ready(p[0])==1);
 close(p[0]);
 assert(ks_fence_ready(p[0])==-EBADF);
 assert(ks_fence_ready(p[1])==-EIO);
 close(p[1]);
 assert(pipe(p)==0);
 close(p[1]);
 assert(ks_fence_ready(p[0])==-EIO);
 close(p[0]);
}
"""
with tempfile.TemporaryDirectory() as d:
 subprocess.run(['cc','-Wall','-Werror','-x','c','-','-o',d+'/test'],input=code,text=True,check=True)
 subprocess.run([d+'/test'],check=True)
 print('6 fence checks passed')
