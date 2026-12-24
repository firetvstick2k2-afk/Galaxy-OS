#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "GalaxyWebPages.h"

namespace GalaxyWeb {
struct Field {const char* name;String value;bool raw=false;};
inline String escape(const String& in){
  String out;out.reserve(in.length()+8);
  for(size_t i=0;i<in.length();++i)switch(in[i]){
    case '&':out+="&amp;";break;case '<':out+="&lt;";break;case '>':out+="&gt;";break;
    case '"':out+="&quot;";break;case '\'':out+="&#39;";break;default:out+=in[i];break;
  }return out;
}
inline String json(const String& in){
  String out;out.reserve(in.length()+8);
  for(size_t i=0;i<in.length();++i){const unsigned char ch=in[i];
    if(ch=='"'||ch=='\\'){out+='\\';out+=static_cast<char>(ch);}
    else if(ch=='\n')out+="\\n";else if(ch=='\r')out+="\\r";else if(ch=='\t')out+="\\t";
    else if(ch>=32)out+=static_cast<char>(ch);
  }return out;
}
inline bool number(const String& s,uint32_t& v){
  if(!s.length()||s.length()>10)return false;uint32_t n=0;
  for(size_t i=0;i<s.length();++i){const char c=s[i];if(c<'0'||c>'9'||n>(UINT32_MAX-static_cast<uint32_t>(c-'0'))/10)return false;n=n*10+c-'0';}
  v=n;return true;
}
inline String navigation(const char* active){
  String out;out.reserve(500);out="<NAV CLASS=\"NAV\">";
  static constexpr const char* names[]={GalaxyLocale::WebText::NavRadio,GalaxyLocale::WebText::NavMemory,GalaxyLocale::WebText::NavConfig,GalaxyLocale::WebText::NavUpdate,GalaxyLocale::WebText::NavPatches,GalaxyLocale::WebText::NavLog};
  static const char* const paths[]={"/","/memory","/config","/update","/patches","/log"};
  for(uint8_t n=0;n<6;++n){
    if(!strcmp(active,paths[n])){out+="<SPAN CLASS=\"ACTIVE\" STYLE=\"flex:1 1 auto;text-align:center;padding:10px 13px;border:1px solid #80a0ff;border-radius:8px;background:#1a2946;color:#80a0ff;font-size:.88rem;font-weight:800\">";out+=names[n];out+="</SPAN>";}
    else{out+="<A HREF=\"";out+=paths[n];out+="\">";out+=names[n];out+="</A>";}
  }out+="</NAV>";return out;
}
// Limit each send to 1024 bytes and give the ESP scheduler a turn between
// flash chunks. No 54 KiB page is assembled as a String in internal RAM.
inline void flash(WebServer& s,const char* data,size_t n){
  while(n&&s.client().connected()){const size_t chunk=n>1024?1024:n;s.sendContent_P(data,chunk);data+=chunk;n-=chunk;delay(1);}
}
inline void flash(WebServer& s,const char* data){flash(s,data,strlen(data));}
inline void render(WebServer& s,const char* p,std::initializer_list<Field> fields){
  while(*p&&s.client().connected()){
    const char* open=strstr(p,"{{");if(!open){flash(s,p);break;}
    flash(s,p,open-p);
    const bool triple=open[2]=='{';const char* name=open+(triple?3:2);const char* close=strstr(name,triple?"}}}":"}}");
    if(!close){flash(s,open);break;}
    bool found=false;for(const auto& f:fields)if(strlen(f.name)==static_cast<size_t>(close-name)&&!strncmp(f.name,name,close-name)){
      if(triple&&f.raw)flash(s,f.value.c_str(),f.value.length());else{const String value=escape(f.value);if(value.length())s.sendContent(value);}found=true;break;
    }
    if(!found && !triple){
      // {{web:Key}} is escaped HTML; {{webjs:Key}} is a quoted JS string.
      const size_t length=static_cast<size_t>(close-name);
      const bool js=length>6&&!strncmp(name,"webjs:",6);
      const bool html=length>4&&!strncmp(name,"web:",4);
      if(js||html){
        const size_t prefix=js?6:4;
        if(const char* translated=GalaxyLocale::WebText::lookup(name+prefix,length-prefix)){
          if(js){
            String value=json(translated);
            value.replace("<","\\u003C");value.replace(">","\\u003E");value.replace("&","\\u0026");
            s.sendContent(String("\"")+value+"\"");
          }else{
            const String value=escape(translated);
            if(value.length())s.sendContent(value);
          }
          found=true;
        }
      }
    }
    if(!found)flash(s,"—");
    p=close+(triple?3:2);
  }
}
inline bool start(WebServer& s,const char* title,const char* active){
  if(ESP.getFreeHeap()<18000||ESP.getMaxAllocHeap()<5000){s.send(503,"text/plain; charset=utf-8",GalaxyLocale::WebText::RadioMemoryBusy);return false;}
  s.sendHeader("Cache-Control","no-store");s.sendHeader("Referrer-Policy","no-referrer");
  s.setContentLength(CONTENT_LENGTH_UNKNOWN);s.send(200,"text/html; charset=utf-8","");
  render(s,GalaxyWebPages::pageStart,{{"title",title}});
  return true;
}
inline void end(WebServer& s){
  render(s,GalaxyWebPages::pageEnd,{
    {"heap_used",String((ESP.getHeapSize()-ESP.getFreeHeap())/1024)},{"heap_free",String(ESP.getFreeHeap()/1024)},
    {"psram_used",String((ESP.getPsramSize()-ESP.getFreePsram())/1024)},{"psram_free",String(ESP.getFreePsram()/1024)}});
  s.sendContent("",0);
}
inline String led(uint32_t hz,bool fm){
  // Generate SVG digits on the browser, keeping the HTML response tiny.
  String val=fm?String(hz/1000000.0,2):String(hz/1000.0,hz%1000?3:0);
  String out;out.reserve(180);out="<SPAN ID=\"galaxyLed\" DATA-FREQ=\"";out+=val;out+="\" DATA-UNIT=\"";out+=fm?"MHz":"kHz";out+="\">";out+=val;out+="</SPAN>";
  return out;
}
static const char ledScript[] PROGMEM=R"HTML(<SCRIPT>(()=>{const el=document.getElementById('galaxyLed'),root=document.getElementById('receiverFrequency');if(!el||!root)return;const ns='http://www.w3.org/2000/svg',segments=['abcdef','bc','abged','abgcd','fgbc','afgcd','afgcde','abc','abcdefg','abfgcd'],x=[4,20,20,4,1,1,4],y=[2,5,20,32,20,5,17],w=[16,3,3,16,3,3,16],h=[3,12,12,3,12,12,3];function draw(value,unit){const key=value+' '+unit;if(root.dataset.rendered===key)return;root.dataset.rendered=key;root.setAttribute('aria-label',key);const frag=document.createDocumentFragment();for(const c of value){const svg=document.createElementNS(ns,'svg');svg.setAttribute('aria-hidden','true');svg.setAttribute('class',c==='.'?'LED-DOT':'LED-DIGIT');svg.setAttribute('viewBox',c==='.'?'0 0 8 37':'0 0 24 37');const count=c==='.'?1:7;for(let i=0;i<count;i++){const r=document.createElementNS(ns,'rect');r.setAttribute('x',c==='.'?1:x[i]);r.setAttribute('y',c==='.'?31:y[i]);r.setAttribute('width',c==='.'?6:w[i]);r.setAttribute('height',c==='.'?6:h[i]);r.setAttribute('fill',c==='.'||segments[Number(c)]?.includes('abcdefg'[i])?'#167bff':'#061630');svg.append(r)}frag.append(svg)}const span=document.createElement('span');span.className='LED-UNIT';span.textContent=unit;frag.append(span);root.replaceChildren(frag)}window.galaxyRenderFrequency=(hz,fm)=>draw(fm?(hz/1000000).toFixed(2):(hz/1000).toFixed(hz%1000?3:0),fm?'MHz':'kHz');draw(el.dataset.freq,el.dataset.unit)})();</SCRIPT>)HTML";
}
