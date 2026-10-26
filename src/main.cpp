#ifndef PL_ONLY_DIAGNOSTIC
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "lighting.h"
#include "playback.h"
#include "language.h"

Config config = defaultConfig();
Lighting lighting;
Playback playback;
WebServer server(80);
Preferences prefs;
uint32_t lastFrame = 0;

void renderFrame(uint32_t now) {
  const Config live=playback.frame(config,now);
  if(playback.takeReset()) lighting.reset(now);
  lighting.render(live,now);
  FastLED.show();
}

void liveState() {
  String json=String("{\"scene\":")+playback.sceneId()+
              ",\"intro\":"+(playback.isIntro()?"true":"false")+
              ",\"message\":\""+playback.message(millis())+"\",\"lights\":[";
  for(uint8_t i=0;i<7;++i) {
    if(i) json+=',';
    json+=playback.isOn(i)?"true":"false";
  }
  json+="]}";
  server.sendHeader("Cache-Control","no-store");
  server.send(200,"application/json",json);
}

bool parseNumber(const String &key, unsigned long minimum, unsigned long maximum, unsigned long &out) {
  const String s = server.arg(key);
  if (s.isEmpty() || s.length() > 6) return false;
  for (size_t i=0; i<s.length(); ++i) if (s[i]<'0' || s[i]>'9') return false;
  out = s.toInt();
  return out >= minimum && out <= maximum;
}
bool parseByte(const String &key, uint8_t &out, uint8_t minimum=0, uint8_t maximum=255) {
  unsigned long value;
  if (!parseNumber(key, minimum, maximum, value)) return false;
  out = value; return true;
}
bool parseWord(const String &key, uint16_t &out, uint16_t minimum, uint16_t maximum) {
  unsigned long value;
  if (!parseNumber(key, minimum, maximum, value)) return false;
  out = value; return true;
}
bool parseBool(const String &key, bool &out) {
  const String s=server.arg(key);
  if (s!="0" && s!="1") return false;
  out=s=="1"; return true;
}
bool parseColor(const String &key, uint32_t &out) {
  const String s=server.arg(key);
  if (s.length()!=7 || s[0]!='#') return false;
  for (size_t i=1;i<s.length();++i) if (!isxdigit(static_cast<unsigned char>(s[i]))) return false;
  out=strtoul(s.c_str()+1,nullptr,16); return true;
}
String hexColor(uint32_t color) {
  char text[8]; snprintf(text,sizeof(text),"#%06lX",static_cast<unsigned long>(color));
  return String(text);
}
void state() {
  String json;
  json.reserve(1400);
  json="{\"enabled\":"+String(config.enabled?"true":"false")+
       ",\"plEnabled\":"+String(config.plEnabled?"true":"false")+
       ",\"wsEnabled\":"+String(config.wsEnabled?"true":"false")+
       ",\"cycleColors\":"+String(config.cycleColors?"true":"false")+
       ",\"plBrightness\":"+String(config.plBrightness)+
       ",\"wsBrightness\":"+String(config.wsBrightness)+
       ",\"houseMode\":"+String(config.houseMode)+
       ",\"groupSize\":"+String(config.groupSize)+
       ",\"interval\":"+String(config.interval)+",\"props\":[";
  for (uint8_t i=0;i<PROP_COUNT;++i) {
    const auto &p=config.props[i];
    if(i) json+=',';
    json+="{\"enabled\":"+String(p.enabled?"true":"false")+",\"mode\":"+String(p.mode)+
          ",\"brightness\":"+String(p.brightness)+",\"color\":\""+hexColor(p.color)+"\"}";
  }
  json+="],\"floors\":[";
  for(uint8_t i=0;i<2;++i) {
    const auto &f=config.floors[i];
    if(i) json+=',';
    json+="{\"enabled\":"+String(f.enabled?"true":"false")+",\"count\":"+String(f.count)+
          ",\"color\":\""+hexColor(f.color)+"\"}";
  }
  json+="]}";
  server.sendHeader("Cache-Control","no-store");
  server.send(200,"application/json",json);
}
bool parseConfig(Config &next) {
  if(!parseBool("enabled",next.enabled) || !parseBool("plEnabled",next.plEnabled) ||
     !parseBool("wsEnabled",next.wsEnabled) || !parseBool("cycleColors",next.cycleColors) ||
     !parseByte("plBrightness",next.plBrightness) || !parseByte("wsBrightness",next.wsBrightness) ||
     !parseByte("houseMode",next.houseMode,0,FLOOR_HALVES) ||
     !parseByte("groupSize",next.groupSize,1,10) || !parseWord("interval",next.interval,150,5000)) return false;
  for(uint8_t i=0;i<PROP_COUNT;++i) {
    String prefix=String("p")+i+"_";
    auto &p=next.props[i];
    if(!parseBool(prefix+"enabled",p.enabled) || !parseByte(prefix+"mode",p.mode,0,PULSE) ||
       !parseByte(prefix+"brightness",p.brightness) || !parseColor(prefix+"color",p.color)) return false;
  }
  for(uint8_t i=0;i<2;++i) {
    String prefix=String("f")+i+"_";
    auto &f=next.floors[i];
    if(!parseBool(prefix+"enabled",f.enabled) || !parseWord(prefix+"count",f.count,0,MAX_WS) ||
       !parseColor(prefix+"color",f.color)) return false;
  }
  next.floors[2].count=0;
  next.floors[2].enabled=false;
  return validConfig(next);
}
void apply() {
  Config next=config;
  if(!parseConfig(next)) {
    server.send(400,"text/plain; charset=utf-8",UI_TEXT("Revisa los valores: como máximo 300 WS2812 en total.", "Check the settings: maximum 300 WS2812 LEDs in total.")); return;
  }
  const bool save=server.arg("save")=="1";
  if(save && prefs.putBytes("scene5",&next,sizeof(next))!=sizeof(next)) {
    server.send(500,"text/plain; charset=utf-8",UI_TEXT("No se pudo guardar. Los ajustes anteriores siguen activos.", "Could not save. The previous settings are still active.")); return;
  }
  config=next;
  playback.fromSetup(config);
  renderFrame(millis());
  state();
}
void setup() {
  Serial.begin(115200);
  FastLED.addLeds<PL9823,23,RGB>(lighting.pl,MAX_PL);
  FastLED.addLeds<WS2812B,19,GRB>(lighting.ws,MAX_WS);
  FastLED.setBrightness(255);
  random16_set_seed(static_cast<uint16_t>(esp_random()));
  if(prefs.begin("halloween",false)) {
    Config saved{};
    if(prefs.getBytesLength("scene5")==sizeof(Config) &&
       prefs.getBytes("scene5",&saved,sizeof(saved))==sizeof(saved) && validConfig(saved)) {
      config=saved;
    } else if(prefs.getBytesLength("scene4")==sizeof(Config) &&
              prefs.getBytes("scene4",&saved,sizeof(saved))==sizeof(saved) && saved.version==4) {
      const Config previous=saved;
      saved.version=5;
      saved.props[0]=previous.props[3]; // Potion.
      saved.props[1]=previous.props[2]; // Fire.
      saved.props[2]=previous.props[0]; // Lantern 1.
      saved.props[3]=previous.props[1]; // Lantern 2.
      if(validConfig(saved)) config=saved;
    } else if(prefs.getBytesLength("scene3")==sizeof(Config) &&
              prefs.getBytes("scene3",&saved,sizeof(saved))==sizeof(saved) && saved.version==3) {
      const Config previous=saved;
      saved.version=5;
      saved.props[0]=previous.props[3];
      saved.props[1]=previous.props[2];
      saved.props[2]=previous.props[0];
      saved.props[3]=previous.props[1];
      saved.floors[0].count=13;
      saved.floors[1].count=13;
      saved.floors[2].count=0;
      saved.floors[2].enabled=false;
      if(validConfig(saved)) config=saved;
    }
  }
  playback.fromSetup(config);
  renderFrame(millis());
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
  if(!WiFi.softAP("Casa-Halloween","calabaza123")) Serial.println("Error Wi-Fi");
  server.on("/",HTTP_GET,[](){server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",HOME_UI);});
  server.on("/setup",HTTP_GET,[](){server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",WEB_UI);});
  server.on("/api/live",HTTP_GET,liveState);
  server.on("/api/scene",HTTP_POST,[](){
    uint8_t id;
    if(!parseByte("id",id,1,4)){server.send(400,"text/plain",UI_TEXT("Escena no valida", "Invalid scene"));return;}
    playback.start(id,millis());
    renderFrame(millis());
    liveState();
  });
  server.on("/api/manual",HTTP_POST,[](){
    uint8_t target;bool enabled;
    if(!parseByte("target",target,0,6) || !parseBool("enabled",enabled)){
      server.send(400,"text/plain",UI_TEXT("Luz no valida", "Invalid light"));return;
    }
    playback.manual(target,enabled);
    renderFrame(millis());
    liveState();
  });
  server.on("/api/live/off",HTTP_POST,[](){playback.off();renderFrame(millis());liveState();});
  server.on("/api/state",HTTP_GET,state);
  server.on("/api/settings",HTTP_POST,apply);
  server.on("/api/off",HTTP_POST,[](){config.enabled=false;playback.fromSetup(config);renderFrame(millis());state();});
  server.on("/api/defaults",HTTP_POST,[](){config=defaultConfig();playback.fromSetup(config);renderFrame(millis());state();});
  server.onNotFound([](){server.send(404,"text/plain",UI_TEXT("No encontrado", "Not found"));});
  server.begin();
  Serial.println("Casa-Halloween / calabaza123 / http://192.168.4.1");
}
void loop() {
  server.handleClient();
  const uint32_t now=millis();
  if(now-lastFrame>=35) {
    lastFrame=now;
    renderFrame(now);
  }
  delay(1);
}
#endif
