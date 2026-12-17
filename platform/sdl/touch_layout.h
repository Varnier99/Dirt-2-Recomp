// Portable counterpart of RPCSX-iOS/RPCS3/UI/Session/PS3TouchControllerView.swift.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>

namespace platform::touch {
enum Control { LT, LB, RB, RT, Y, B, A, X, LS, RS, Back, Start, Dpad, LeftStick, RightStick, Count };
struct Rect {
    float x=0, y=0, w=0, h=0;
    float cx() const { return x+w/2; }
    float cy() const { return y+h/2; }
    bool contains(float px, float py, float extra=0) const {
        return px>=x-extra && px<=x+w+extra && py>=y-extra && py<=y+h+extra;
    }
};
struct Contact { Control control; float x, y; };
class Layout {
public:
    std::array<Rect, Count> rects{};
    // SDL touch and finger IDs together identify a contact across devices.
    std::map<std::pair<uint64_t,uint64_t>, Contact> contacts;
    float width=0, height=0;
    float userScale=1.0f;
    Rect minusBtn{}, plusBtn{};
    void resize(float w, float h, Rect safe) {
        contacts.clear(); width=w; height=h;
        // Scale proportionally for tablets (e.g. iPad Pro) and user live resize.
        const float baseScale=std::clamp(h/430.f,1.0f,1.75f);
        const float s=std::clamp(baseScale*std::clamp(userScale,0.60f,2.20f),0.65f,2.60f);
        const float inset=14.f*std::min(s,1.5f), bottom=std::max(18.f*std::min(s,1.5f), h-safe.y-safe.h+12.f);
        const float left=safe.x+inset, right=w-safe.x-safe.w+inset;
        const float gap=std::max(72.f,std::min(std::clamp(w*.18f,108.f,220.f),w-left-right-192.f));
        const float cluster=std::min(320.f*s,(w-left-right-gap)*.5f);
        const float dp=std::clamp(std::min(h*.32f*std::min(userScale,1.6f),cluster*.47f),72.f,132.f*s);
        const float stick=std::clamp(std::min(h*.25f*std::min(userScale,1.6f),cluster*.36f),58.f,104.f*s);
        const float face=std::clamp(dp*.34f,30.f,46.f*s);
        const float offset=(face+std::max(10.f,face*.24f))/std::sqrt(2.f), span=offset*2+face;
        const float sh=std::clamp((cluster<160?32.f:36.f)*std::min(s,1.6f),28.f,58.f);
        const float sw=std::min(80.f*s,(cluster-8.f)/2.f);
        const float lsH=std::clamp(28.f*std::min(s,1.5f),24.f,42.f);
        const float upper=std::max(dp,span), stack=lsH+8.f+stick;
        const float body=upper+stick+8.f>cluster?upper+14.f+stack:std::max(upper+18.f,stack);
        const float base=h-bottom, top=std::max(safe.y+12.f, base-sh-14.f-body), controls=top+sh+14.f;
        const float rx=w-right-cluster;
        rects[LT]={left,top,sw,sh}; rects[LB]={left+sw+8.f,top,sw,sh};
        rects[RT]={w-right-sw,top,sw,sh}; rects[RB]={w-right-sw*2.f-8.f,top,sw,sh};
        rects[Dpad]={left,controls,dp,dp};
        auto center=[&](Control c,float x,float y,float a,float b) { rects[c]={x-a/2,y-b/2,a,b}; };
        const float fx=w-right-span/2, fy=controls+span/2;
        center(Y,fx,fy-offset,face,face); center(B,fx+offset,fy,face,face);
        center(A,fx,fy+offset,face,face); center(X,fx-offset,fy,face,face);
        rects[LeftStick]={left+cluster-stick,base-stick,stick,stick};
        rects[RightStick]={rx,base-stick,stick,stick};
        center(LS,rects[LeftStick].cx(),base-stick-8.f-lsH/2.f,std::min(48.f*s,stick),lsH);
        center(RS,rects[RightStick].cx(),base-stick-8.f-lsH/2.f,std::min(48.f*s,stick),lsH);
        const float metaH=std::clamp(30.f*std::min(s,1.5f),26.f,44.f);
        const float meta=std::min((gap<180?40.f:62.f)*std::min(s,1.5f),(gap-44.f-16.f)/2.f);
        center(Back,w/2-30.f-meta/2,base-metaH/2,meta,metaH);
        center(Start,w/2+30.f+meta/2,base-metaH/2,meta,metaH);
        const float rzW=std::clamp(34.f*baseScale,32.f,52.f), rzH=std::clamp(26.f*baseScale,26.f,40.f);
        const float rzY=safe.y+10.f;
        minusBtn={w/2-rzW-6.f,rzY,rzW,rzH};
        plusBtn={w/2+6.f,rzY,rzW,rzH};
    }
    int hit(float x,float y,bool buttonsOnly=false) const {
        const int end=buttonsOnly?Dpad:Count;
        for(int i=0;i<end;++i) if(rects[i].contains(x,y)) return i;
        int best=-1; float distance=1e30f;
        for(int i=0;i<end;++i) if(rects[i].contains(x,y,i<Dpad?8:10)) {
            float dx=x-rects[i].cx(),dy=y-rects[i].cy(),d=dx*dx+dy*dy;
            if(d<distance) { best=i; distance=d; }
        }
        return best;
    }
    bool occupied(int c, std::pair<uint64_t,uint64_t> except) const {
        for(auto& [id,t]:contacts) if(id!=except && t.control==c) return true;
        return false;
    }
    void down(uint64_t device,uint64_t finger,float x,float y) {
        const auto id=std::make_pair(device,finger); int c=hit(x,y);
        if(c>=0 && !occupied(c,id)) contacts.insert_or_assign(id,Contact{Control(c),x,y});
    }
    void move(uint64_t device,uint64_t finger,float x,float y) {
        const auto id=std::make_pair(device,finger); auto it=contacts.find(id);
        if(it==contacts.end()) return;
        int c=hit(x,y,true);
        if(it->second.control<Dpad && c>=0 && !occupied(c,id)) it->second.control=Control(c);
        it->second.x=x; it->second.y=y;
    }
    std::pair<float,float> stick(const Contact& t) const {
        auto r=rects[t.control]; float x=(t.x-r.cx())/(r.w/2),y=(r.cy()-t.y)/(r.h/2);
        float length=std::max(1.f,std::hypot(x,y)); return {x/length,y/length};
    }
    template<class State> State snapshot() const {
        State s;
        constexpr uint16_t masks[]={0,0x100,0x200,0,0x8000,0x2000,0x1000,0x4000,0x40,0x80,0x20,0x10};
        for(auto& [id,t]:contacts) {
            if(t.control==Dpad) {
                auto r=rects[Dpad]; float x=(t.x-r.cx())/(r.w/2),y=(r.cy()-t.y)/(r.h/2);
                if(std::hypot(x,y)<.2f) continue;
                if(y>.28f) s.buttons|=1; if(y<-.28f) s.buttons|=2;
                if(x<-.28f) s.buttons|=4; if(x>.28f) s.buttons|=8;
            } else if(t.control>=LeftStick) {
                auto [x,y]=stick(t);
                if(t.control==LeftStick) { s.lx=int16_t(x*32767); s.ly=int16_t(y*32767); }
                else { s.rx=int16_t(x*32767); s.ry=int16_t(y*32767); }
            } else if(rects[t.control].contains(t.x,t.y,8)) {
                if(t.control==LT) s.lt=255; else if(t.control==RT) s.rt=255;
                else s.buttons|=masks[t.control];
            }
        }
        return s;
    }
};
}
