#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <random>
#include <future>
using namespace std;
constexpr int W=1920,H=1080;
constexpr float pi=3.14159265f;
struct V{
 float x,y,z;
 constexpr V operator+(V b) const{return{x+b.x,y+b.y,z+b.z};}
 V operator*(float a) const{return{x*a,y*a,z*a};}
 void operator+=(V b){*this=*this+b;}
 V rot(float a)const{return{x*cosf(a)-y*sinf(a),x*sinf(a)+y*cosf(a),z};}
 V tilt(float a)const{return{x,y*cosf(a)-z*sinf(a),y*sinf(a)+z*cosf(a)};}
};
float sat(float u){return clamp(u,0.f,1.f);}
float s(float a,float b,float t){float u=sat((t-a)/(b-a));return u*u*(3-2*u);}
float bell(float x){return expf(-x*x);}
V mix(V a,V b,float f){return a*(1-f)+b*f;}
struct Canvas{
 vector<V> a; int w,h;
 Canvas(int d):a(W*H/d/d),w(W/d),h(H/d){}
 void dot(float x,float y,V c){
 x+=w/2;y+=h/2;if(x<0||x>=w-1||y<0||y>=h-1)return;
 int i=int(y)*w+int(x); x-=int(x);y-=int(y);
 a[i]+=c*((1-x)*(1-y));a[i+1]+=c*(x*(1-y));a[i+w]+=c*((1-x)*y);a[i+w+1]+=c*(x*y);
 }
 void blur(int r){
 vector<V>b(a.size());
 for(int p=0;p<3;p++){
 for(int j=0;j<h;j++){V v{};for(int i=-r;i<w;i++){
 if(i+r<w)v+=a[j*w+i+r];
 if(i>r)v+=a[j*w+i-r-1]*-1;
 if(i>=0)b[j*w+i]=v*(1.f/(2*r+1));}}
 for(int i=0;i<w;i++){V v{};for(int j=-r;j<h;j++){
 if(j+r<h)v+=b[(j+r)*w+i];
 if(j>r)v+=b[(j-r-1)*w+i]*-1;
 if(j>=0)a[j*w+i]=v*(1.f/(2*r+1));}}
 }}
 V get(int x,int y,int d){
 int i=y/d*w+x/d;if(x>=W-d||y>=H-d)return a[i];
 float f=float(x%d)/d;return mix(mix(a[i],a[i+1],f),mix(a[i+w],a[i+w+1],f),float(y%d)/d);}
};
using Frame=vector<unsigned char>;
unsigned char tone[65536];
