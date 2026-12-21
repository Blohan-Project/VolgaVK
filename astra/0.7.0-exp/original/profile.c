/* MIT. Android arm64, once during panvk_debug_init_once. */
typedef unsigned long long U;
extern int __system_property_get(const char *,char *);
extern int __android_log_print(int,const char*,const char*,...);
extern char *getenv(const char*);
static int eq(const char *a,const char *b){
 if(!a)return 0;
 while(*a && *a==*b){a++;b++;}
 return *a==*b;
}
static unsigned choose(const char *dev,const char *board,const char *mode,const char **label){
 unsigned mask=0;
 if(eq(dev,"shiba")||eq(dev,"husky")){
   *label="pixel8-noafbc"; mask=16;
 }else if(eq(dev,"TECNO-LJ9")||eq(dev,"LJ9")||eq(dev,"TECNO-LJ9n")||eq(board,"mt6897")){
   *label="mt6897-noafbc-no_crc"; mask=16|524288;
 }else *label="default";
 if(eq(mode,"base")){*label="base"; mask=0;}
 if(eq(mode,"diag")){*label="diag"; mask=0x80038;}
 if(eq(mode,"noafbc")){*label="noafbc"; mask=16;}
 return mask;
}
U profile(U flags){
 char dev[96],board[96]; const char *name;
 dev[0]=board[0]=0;
 __system_property_get("ro.product.device",dev);
 __system_property_get("ro.board.platform",board);
 unsigned mask=choose(dev,board,getenv("AETHERVK_PROFILE"),&name);
 __android_log_print(4,"AetherVK","0.7.0 EXP device=%s board=%s profile=%s added=0x%x effective=0x%llx",dev,board,name,mask,flags|mask);
 return flags|mask;
}
