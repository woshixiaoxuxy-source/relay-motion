#include "glow.h"
#include <string>
#include <stdexcept>
using namespace std;
#include "palette.h"
constexpr int D=348,CY=-85;
constexpr float tx=0,ty=CY;
unsigned char badge[D][D][4],letters[150][500];
float sq(float v){return v*v;}
float cubic(float a){return a*a*a;}
float smoother(float u){u=sat(u);return cubic(u)*(u*(6*u-15)+10);}
struct Random{
 unsigned v=123;
 float operator()(){v^=v<<13; v^=v>>17; v^=v<<5;return float(v>>8)/16777216;}
 float sym(){return 2*(*this)()-1;}
};
// Travel is parameterized by time. Every derivative dx/dt is nonnegative.
// A rider may exit right or come to rest on the logo center. There are no resets.
constexpr int samples=2550;
constexpr float lifetime[]={1.24f,1.10f,.40f,.38f};
float lead(int shot,float t){
 switch(shot){
 case 0: {float d=t-1.50f;return 353*d+211*cubic(d);}
 case 1: {float d=t-3.62f;return 391*d+290*cubic(d);}
 case 2: {float d=t-6.04f;return 3160*d+5400*cubic(d);}
 default:{float d=max(6.47f-t,0.f);return tx-2600*d*d;}
 }
}
float smile(float x){return 219-.0026f*x*x;}
float path(int shot,float x){
 if(shot==0){
   if(x< -219){float a=(-x-219)*.00135f;return -143-124*sinf(a*4.43f)+270*a;}
   if(x>219){float a=(x-219)*.00135f;return -143-142*sinf(a*3.31f)+72*a;}
   return -143+65*cosf(x*pi/438);
 }
 if(shot==1){
   if(abs(x)<=210)return smile(x);
   float v=(abs(x)-210)*.00134f;
   return smile(210)-150*sinf(5.41f*v)+101*v;
 }
 if(shot==2)return CY+44*sinf(.004*x)-.095f*x;
 return ty+.157f*(tx-x)+65*sinf((tx-x)*.0056f);
}
struct Scene{
 float t; Canvas sharp{1},near{4},haze{16};
 Scene(float time):t(time){}
 void light(float x,float y,V c){
   sharp.dot(x,y,c);near.dot(x/4,y/4,c*.057f);haze.dot(x/16,y/16,c*.0085f);
 }
 void cross(float x,float y,V hue,float k,float span){
   if(k<.0001f || x < -1600 || x>1600)return;
   for(int i=-550;i<=550;++i){
     float a=bell(i/span);
     light(x+i,y,hue*(a*k*1.5f));light(x+i,y+1,hue*(a*a*k*.42f));
     if(abs(i)<89)light(x,y+i,hue*(bell(i/23.f)*k*.53f));
   }
   for(int j=0;j<2500;++j){
     float a=2.3999632f*j,r=27*sqrtf(j/2500.f);
     light(x+r*cosf(a),y+r*sinf(a),hue*(k*bell(r/12)*3.2f));
   }
 }
 // A sparse, shallow-focus volume behind the light.
 void atmosphere(){
   Random rnd{14129};
   float dim=s(0,.88,t)*(1-s(5.7,6.62,t));
   for(int j=0;j<6800;j++){
     float z=rnd(),x=rnd.sym()*1580+sq(z)*94*t,y=rnd.sym()*610+z*23*sinf(t*.83f+z*26);
     float intensity=dim*(.15f+.85f*sq(sinf(rnd()*5+t*1.6f)))*sq(sq(rnd()))*sq(z);
     V c=(j%15==0?mint:cyan)*intensity;
     if(j%12)light(x,y,c*3.4f);
     else{
       float r=1+8*sq(rnd());
       for(int k=0;k<44;k++){
         float a=2.39996f*k,f=sqrtf(k/44.f);
         sharp.dot(x+r*cosf(a)*f,y+r*sinf(a)*f,c*((1-f)*.63f));
       }
     }
   }
   // Light is transmitted through the fabric in the same direction as the signals.
   if(t>6.6f)return;
   for(int i=0;i<95;i++){
     float v=i/94.f;
     for(int j=0;j<355;j++){
       float x=(j-177)*6.15f+sin(i*.52f)*3;
       float h=.0051f*x-1.72f*t+v*3.32f;
       float y=398+v*286+117*sinf(h)+80*cosf(x*.008f-t*2+v*.92f);
       float ripple=.23f+1.4f*bell((x-lead(0,t)+340)/365)+1.4f*bell((x-lead(1,t)+400)/350);
       float c=dim*2.f*ripple*(1-s(0,.87,v))*(.78f+.22f*sinf(j*.34f-i*.25f-t*4));
       light(x,y,blue*c);
     }
   }
 }
 // Cubic history samples are shared by every filament. No point on
 // the wake is emitted further to the right than the leading particle.
 void beam(int shot){
   float x0=lead(shot,t),y0=path(shot,x0);
   float duration=lifetime[shot];
   if(x0< -1310||lead(shot,t-duration)>1150||t>6.88f)return;
   bool lime=shot%2;
   V ink=lime?green:blue,sheen=lime?mint:cyan;
   float gain=shot==3?1-s(6.36,6.53,t):shot==1?1-s(4.79,5.45,t):1;
   float depth=shot<2?1.f:.76f;
   float strength=gain*(shot==2?1.42f:1.f);
   float flare=shot<2?.78f+.60f*s(180,650,abs(x0)):.68f;
   Random rnd{unsigned(951+shot*491)};
   const int count=samples;
   struct Sample{float x,y,age,w,fall,phi;};
   Sample prev[count+1];
   float last=x0;
   for(int k=0;k<=count;k++){
     float f=k/float(count),a=t-f*duration,x=lead(shot,a);
     float dx=max(.014f,last-x);
     float wave=1.45f*sinf(x*.0031f-1.9f*t)+x*.0068f-3.1f*t;
     float bloom=(shot<2?1.f:.68f)*(126+50*cosf(x*.0063f-3.f*t+shot*3.1f))*(.66f+.92f*s(210,710,abs(x)));
     float width=bloom*(1-expf(-.0069f*(x0-x)))*(.72f+.7f*f);
     prev[k]={x,path(shot,x),f,width,dx*(1-s(.025f,1,f)),wave};
     last=x;
   }
   for(int j=0;j<105;j++){
     float v=rnd.sym(),q=rnd.sym(),a=rnd()*pi*2;
     float weight=flare*(.26f+1.49f*sq(sq(rnd())))*(j%13?.84f:2.45f);
     float loose=(j<14?.12f:1.f);
     V color=mix(ink,sheen,.05f+.87f*sq(rnd()));
     if(j%12==0)color=mix(color,pearl,.36f);
     for(auto p:prev){
       if(p.x< -1040)break;
       if(p.x>1040)continue;
       float phase=p.phi+q*1.34f;
       float yy=p.y+loose*p.w*(.75f*sinf(phase)+.41f*v*cosf(phase*1.4f)+.14f*sinf(phase*1.8f+a));
       float glint=.43f+.66f*sq(cosf(.013f*p.x-6*t+a));
       light(p.x,yy,color*(strength*weight*glint*p.fall));
     }
   }
   for(auto p:prev){
     float c=strength*p.fall*(.08f+2.6f*bell(p.age*4.9f));
     light(p.x,p.y,pearl*(c*.97f));
     light(p.x,p.y-1,ink*(c*1.68f));light(p.x,p.y+1,sheen*c);
   }
   for(int j=0;j<2900;j++){
     float a=rnd(),v=rnd.sym(),energy=rnd(),q=rnd();
     float x=-1330+a*2440+q*360*(t-(shot==0?1.45f:shot==1?3.62f:6.14f));
     if(x>x0||x< -965||x>965)continue;
     float d=x0-x,reach=shot>1?940:845;
     float e=s(0,64,d)*(1-s(16,reach,d));
     float y=path(shot,x)+cubic(v)*(200+q*110)*s(0,390,d)*depth;
     float k=strength*e*sq(energy)*2.8f;
     for(int i=0;i<9;i++)light(x-i*sq(q)*1.59f,y,mix(ink,sheen,a)*(k*.84f*(1-i/9.f)));
   }
   cross(x0,y0,mix(ink,sheen,.47f),strength*3.45f,127);
 }
 // Tiny beads on three curved surfaces: the two eyes and the smile.
 void face(){
   if(t<.58f||t>6.55f)return;
   float wipe=lead(2,t);
   // Compress the right eye into a short, curved wink before the final pass.
   float wink=smoother((t-4.86f)/.14f)*(1-smoother((t-5.116f)/.192f));
   Random rnd{341981};
   for(int part=0;part<3;part++){
     bool mouth=part==2;
     float cx=part?219:-219;
     int n=mouth?38500:28000;
     float marker=mouth?lead(1,t):lead(0,t);
     for(int j=0;j<n;j++){
       float a=rnd()*2*pi,r=sqrtf(rnd()),variation=rnd(),b=rnd(),b2=rnd(),w=rnd();
       float u=r*cosf(a),v=r*sinf(a),z=sqrtf(max(0.f,1-r*r));
       float x=cx+u*80,y=-143+v*125,lightness=.5f+.5f*v;
       float dx=x-cx,dy=y+143;
       if(mouth){
         float h=rnd.sym()*246;
         float anchor=clamp(h,-210.f,210.f);
         float px=.0052f*anchor,normal=1/sqrtf(1+px*px);
         float off=rnd.sym()*36;
         r=hypotf(off,h-anchor)/36;
         if(r>1)continue;
         z=sqrtf(1-r*r);v=off/36;
         x=anchor+normal*((h-anchor)+off*px);
         y=smile(anchor)+normal*(off-(h-anchor)*px);
         dx=x-anchor;dy=y-smile(anchor);
         lightness=s(-240,230,x);
       }
       if(part==1) y=-143+dy*(1-.835f*wink)+wink*(56*u*u-21);
       float progress=mouth?marker-x:marker-cx-.36f*dx-.21f*abs(dy);
       float on=s(-3,63,progress);
       if(on<=0)continue;
       float spread=wipe-x+95*(b2-.5f)-.14f*y;
       float escape=sat(spread/1200);
       if(escape>=1)continue;
       float flow=s(0,1,escape);
       float fade=(1-s(.005f,.49f,escape));
       float shimmer=sq(sq(cosf(x*.025f-y*.012f-t*3.6f+9*variation)));
       float glitter=sq(sq(sq(w)))*(.38f+shimmer);
       float pulse=bell((progress-80)/108);
       float rim=powf(r,8);
       float sheen=bell((z-.85f)*6)*bell((v+.4f)*4.5f);
       float dist=(b<.085f?1+108*sq(1-b/.085f):1.4f)+4*(1-z);
       float dispersion=dist*(.74f+.26f*sinf(6*variation+t*2));
       x+=dispersion*cosf(a)+flow*(720+920*b);
       y+=dispersion*sinf(a)+escape*460*(b2-.5f);
       V color=mouth?mix(cyan,green,lightness):mix(blue*.82f,cyan,lightness);
       color=mix(color,pearl,.25f*rim+.49f*sheen+.32f*glitter);
       float exposure=(.14f+.26f*z+.83f*rim+1.65f*glitter)*(.54f+.46f*b2);
       float gain=on*(.99f+1.86f*pulse)*fade*(1-s(5.77,6.01,t)*.35f);
       if(b<.085f)gain*=.65f;
       if(part==1)gain*=1-.61f*wink;
       float gleam=bell((x+y*.44f+52*z-1140*(t-5.132f))/87);
       gain*=.94f+.86f*gleam;
       color=mix(color,pearl,gleam*.43f);
       light(x,y,color*(exposure*gain));
       if(w>.984f){
         float d=gain*shimmer*.94f;
         for(int ii=-3;ii<=3;ii++){
           light(x+ii,y,color*(d*bell(ii/2.65f)));
           light(x,y+ii,color*(d*bell(ii/2.65f)));
         }
       }
     }
   }
   for(int sign:{-1,1}){
      float when=1.5f+.53f*sign,dt=t-when;
      if(dt>=0&&dt<.60f){
        float f=1-cubic(1-dt/.60f);
        for(int i=0;i<2400;i++){
           float a=i*pi/1200.f;
           light(sign*219+(11+225*f)*cosf(a),-143+(11+244*f)*sinf(a),
                 cyan*(.28f*s(.0,.07,dt)*(1-s(.07,.59,dt))));
        }
      }
      cross(sign*219-27,-196,cyan,.62f*bell((t-when-.23f)/.095f)+.28f*bell((t-5.16f-sign*.207f)/.151f),65);
   }
 }
 // Final lens sweep, with a forward-facing fan of sparks.
 void impact(){
   float x0=lead(2,t);
   if(t<5.57||t>7.2)return;
   float kick=bell((t-6.04f)/.12f);
   cross(x0,path(2,x0),cyan,kick*7,340);
   Random rnd{38};
   for(int i=0;i<5100;i++){
     float x=rnd.sym()*384,y=rnd.sym()*270,r=rnd(),q=rnd();
     float slant=rnd.sym();
     float dt=t-(6.04f+x/3160)+.02f*q;
     if(dt<=0||dt>.67f)continue;
     float l=dt*(1380+2290*r);
     float slope=.0019f*(y+44)+slant*.19f;
     float power=s(0,.056f,dt)*(1-s(.04f,.53f,dt))*sq(q);
     for(int k=0;k<16;k++){
       float d=l*(1-k*.0035f);
       light(x+d,y+slope*d,(i%13?cyan:mint)*(power*(1-k/16.f)*.67f));
     }
   }
   float dt=t-6.47f;
   if(dt>=0&&dt<.52f){
     float f=1-cubic(1-dt/.52f);
     for(int i=0;i<2100;i++){
       float a=i*pi/1050.f;
       light(tx+(40+122*f)*cosf(a),ty+(40+122*f)*sinf(a),
             green*(.55f*s(.0,.055,dt)*(1-s(.055,.44,dt))));
     }
   }
 }
 Frame paint(){
   atmosphere();face();
   for(int i=0;i<4;i++)beam(i);
   impact();near.blur(3);haze.blur(6);
   Frame out(W*H*3);Random noise{101};
   float focus=s(0,1,t),swap=lead(2,t);
   float badgeOn=s(5.9,6.18,t),ping=bell((t-6.46f)/.099f);
   float outer=bell((t-6.04f)/.13f);
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){
     int i=y*W+x,X=x-W/2,Y=y-H/2;
     float d=(X*X+sq(Y+75))/320000.f;
     float fog=1/sq(1+d);
     V bg=V{.006f,.013f,.032f}+blue*.11f*(fog*(.38f+.62f*focus));
     bg+=blue*.094f*(badgeOn*fog*fog);
     V c=sharp.a[i]+near.get(x,y,4)+haze.get(x,y,16)+bg;
     if(t>5.48){
       float offset=X-swap+.18f*(Y-CY);
       c+=(cyan*.77f+pearl*.12f)*(outer*1.52f/(1+sq(offset/81)+sq((Y-CY)/180.f)));
       int ix=X+D/2,iy=Y-CY+D/2;
       if(ix>=0&&ix<D&&iy>=0&&iy<D){
         auto p=badge[iy][ix];
         float mask=s(-90,70,-offset)*p[3]/255.f;
         float radius=hypotf(X-tx,Y-ty);
         V color=V{float(p[0]),float(p[1]),float(p[2])}*(1/255.f);
         auto inv=[](float v){return -logf(max(.002f,1-v));};
         V mark={inv(color.x),inv(color.y),inv(color.z)};
         float polish=bell((X+.48f*(Y-CY)-1010*(t-6.29f))/59);
         V luster=pearl*(polish*.33f)+green*(ping*.48f*bell(radius/53));
         V pass=sharp.a[i]+near.get(x,y,4)+haze.get(x,y,16);
         c=mix(c,mark+luster+pass*(.84f*bell((t-6.323f)/.137f)),mask);
       }
       if(abs(X)<250&&abs(Y-149)<75){
         float a=smoother((t-6.122f-(X+190)*.00072f)/.282f);
         float v=letters[Y-149+75][X+250]/255.f;
         c+=V{3.22f,3.85f,4.45f}*(v*a*a);
       }
     }
     float grain=noise()*1.7f;
     auto encode=[&](float v){return (unsigned char)min(255.f,tone[clamp(int(v*4096),0,65535)]+grain);};
     out[3*i]=encode(c.x);out[3*i+1]=encode(c.y);out[3*i+2]=encode(c.z);
   }
   return out;
 }
};
Frame render(int n){return Scene(n/60.f).paint();}
void readData(const char*file,void*buf,size_t n){
 auto f=fopen(file,"rb");
 if(!f||fread(buf,1,n,f)!=n)throw runtime_error("Run python3 lockup.py first");
 fclose(f);
}
int main(int argc,char**argv){
 for(int i=0;i<65536;i++)tone[i]=255*(1-exp(-i/4096.f));
 readData("badge.raw",badge,sizeof badge);
 readData("type.raw",letters,sizeof letters);
 for(int shot=0;shot<4;++shot){
   for(int n=0;n<480;n++){
     float t=n/60.f;
     if(lead(shot,t+1/60.f)<lead(shot,t))throw runtime_error("Leader reversed");
     for(int j=0;j<=samples;j++){
       float tail=lead(shot,t-j/float(samples)*lifetime[shot]);
       if(tail>lead(shot,t)+.0001f)throw runtime_error("Wake overtook leader");
     }
   }
 }
 vector<future<Frame>> jobs;
 int start=argc>1?atoi(argv[1]):0,stop=argc>2?atoi(argv[2]):480,step=argc>3?atoi(argv[3]):1;
 auto flush=[&](){auto f=jobs.front().get();fwrite(f.data(),1,f.size(),stdout);jobs.erase(jobs.begin());};
 for(int n=start;n<stop;n+=step){jobs.push_back(async(launch::async,render,n));if(jobs.size()>=5)flush();}
 while(jobs.size())flush();
}
