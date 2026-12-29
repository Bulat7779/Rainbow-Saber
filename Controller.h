#pragma once
#include "Config.h"
#include <WiFi.h>
#include <WebServer.h>
#include <FastLED.h>
#include "Panel.h"

namespace saber {
WebServer http(80);
bool online = false, pwmOK = false;
CRGB pixels[PIXELS];
uint16_t heat[PIXELS] = {};
uint16_t bladeLevel = 0, mv = 0;
uint32_t started = 0, lowAt = 0, lastSample = 0, lastFrame = 0, gaugeAt = 0;
bool gauge = false, cooling = false, low = false, tripped = false;
struct Zone {
  bool on;
  uint32_t color;
  uint8_t brightness, mode;
};
Zone blade{false, 0x19DBFF, 55, 0}, chain{false, 0xFF701F, 55, 3};
struct Button {
  uint8_t pin;
  int level, raw;
  uint32_t changed;
  explicit Button(uint8_t p):pin(p),level(HIGH),raw(HIGH),changed(0){}
  void begin() {
    pinMode(pin, INPUT_PULLUP);
    delay(2);
    level = raw = digitalRead(pin);
  }
  bool click(uint32_t now) {
    int r = digitalRead(pin);
    if (r != raw) { raw = r; changed = now; }
    if (level == raw || now - changed < 25) return false;
    level = raw;
    return LATCHING || level == LOW;
  }
};
Button s1(KEY_BLADE), s2(KEY_MODE), s3(KEY_CHAIN);

bool valid() { return mv >= 2500 && mv <= 4300; }
bool ready() { return pwmOK && valid() && !tripped && mv >= START_MV; }
int percent() {
  const int v[] = {3300,3500,3600,3700,3800,3900,4000,4100,4200};
  const int p[] = {0,10,20,35,50,65,80,90,100};
  if (!valid()) return -1;
  if (mv <= v[0]) return 0;
  for (int i=1;i<9;++i) if (mv < v[i])
    return p[i-1]+(mv-v[i-1])*(p[i]-p[i-1])/(v[i]-v[i-1]);
  return 100;
}
void output(CRGB c) {
  if (!pwmOK) return;
  ledcWrite(RED_PIN,c.r);
  ledcWrite(GREEN_PIN,c.g);
  ledcWrite(BLUE_PIN,c.b);
}
void blackout() {
  gauge = blade.on = chain.on = cooling = false;
  bladeLevel = 0;
  memset(heat,0,sizeof(heat));
  output(CRGB(0,0,0));
  FastLED.clear(true);
}
void sample(uint32_t now) {
  uint32_t sum=0;
  for(int i=0;i<16;++i) sum += analogReadMilliVolts(BAT_PIN);
  // 10k / 10k, ADC1. Keep the averaging window short to detect voltage drops.
  mv = (sum * 2UL * CAL_PERMILLE + 8000UL) / 16000UL;
  if (!valid()) {
    if (blade.on || bladeLevel || chain.on || cooling || gauge) blackout();
    low=false;
  } else if (mv < CUT_MV) {
    if (!low) { low=true; lowAt=now; }
    if (!tripped && now-lowAt>=3000) { tripped=true; blackout(); }
  } else low=false;
}
bool power(Zone &z,bool on) {
  if (on && !z.on && !ready()) return false;
  if (gauge) { gauge=false; FastLED.clear(true); }
  if (&z == &chain && on && !chain.on) { started=millis(); cooling=true; }
  z.on=on;
  return true;
}
void cycle() {
  const uint32_t colors[] = {0xFF0000,0x0000FF,0x00FF00,0xA000FF,0xFFFFFF};
  int k=-1;
  if (blade.mode) k=4+blade.mode;
  else for(int i=0;i<5;i++) if (colors[i]==blade.color) k=i;
  k=(k+1)%8;
  blade.mode=k<5 ? 0 : k-4;
  blade.color=k<5 ? colors[k] : 0xFF0000;
}
CRGB tint(const Zone &z,uint32_t now,int i=0) {
  CRGB c(uint8_t(z.color >> 16),uint8_t(z.color >> 8),uint8_t(z.color));
  if (z.mode==1) c=CHSV(uint8_t(now/20+i*256/PIXELS),255,255);
  if (z.mode==2) c.nscale8_video(beatsin8(12,12,255));
  if (z.mode==3) c.nscale8_video(100+scale8(inoise8(uint16_t(now)),155));
  return c;
}
void frame(uint32_t now) {
  if (blade.on) bladeLevel = bladeLevel>1180 ? 1200 : bladeLevel+20;
  else bladeLevel = bladeLevel>30 ? bladeLevel-30 : 0;
  CRGB c=tint(blade,now);
  uint8_t fade=bladeLevel*255UL/1200;
  c.nscale8_video(scale8(dim8_raw(fade),(BLADE_MAX*blade.brightness+99)/100));
  output(c);
  if (gauge) {
    if (now-gaugeAt>=2000) { gauge=false; FastLED.clear(true); }
    return;
  }
  if (!cooling && !chain.on) return;
  cooling=false;
  for (int i=0;i<PIXELS;++i) {
    const bool warming=chain.on && now-started>=1200UL*i/(PIXELS-1);
    const int step=170+170*i/(PIXELS-1);
    if (warming) heat[i]=heat[i]>25296 ? 25500 : heat[i]+204;
    else heat[i]=heat[i]>step ? heat[i]-step : 0;
    if (heat[i]) cooling=true;
    uint8_t t=heat[i]/100;
    if (chain.mode==3) {
      // Moving red to yellow highlights
      uint8_t noise=inoise8(uint16_t(i*24+now/6),uint16_t(now/12));
      uint8_t h=scale8(t,255-scale8(noise,130));
      pixels[i]=CRGB(qadd8(h,h),scale8(qsub8(h,105),240),0);
    } else {
      pixels[i]=tint(chain,now,i);
      pixels[i].nscale8_video(t);
    }
  }
  FastLED.setBrightness((CHAIN_MAX*chain.brightness+99)/100);
  FastLED.show();
}
void state(int code=200) {
  char body[380];
  snprintf(body,sizeof(body),
    "{\"bOn\":%d,\"bColor\":\"%06lX\",\"bLevel\":%d,\"bMode\":%d,"
    "\"cOn\":%d,\"cColor\":\"%06lX\",\"cLevel\":%d,\"cMode\":%d,"
    "\"mv\":%u,\"pct\":%d,\"ready\":%d,\"trip\":%d,\"pwm\":%d}",
    blade.on,(unsigned long)blade.color,blade.brightness,blade.mode,
    chain.on,(unsigned long)chain.color,chain.brightness,chain.mode,
    (unsigned)mv,percent(),ready(),tripped,pwmOK);
  http.sendHeader("Cache-Control","no-store");
  http.send(code,"application/json",body);
}
bool decimal(const String &s) {
  if (!s.length() || s.length()>3) return false;
  for (int i=0;i<(int)s.length();++i) if(s[i]<'0'||s[i]>'9') return false;
  return true;
}
void change() {
  if(http.header("X-Saber")!="1" || http.args()<1) return state(400);
  String k=http.argName(0), v=http.arg(0);
  if(k=="off" && v=="1") { blackout(); return state(); }
  if(k.length()<2 || (k[0]!='b' && k[0]!='c')) return state(400);
  Zone &z=k[0]=='b'?blade:chain;
  String field=k.substring(1);
  if(field=="Color") {
    if(v.length()!=6) return state(400);
    for(int i=0;i<6;i++) if (!isxdigit((unsigned char)v[i])) return state(400);
    z.color=strtoul(v.c_str(),nullptr,16);
    z.mode=0;
  } else {
    if(!decimal(v)) return state(400);
    int val=v.toInt();
    if(field=="On" && val<=1) { if(!power(z,val)) return state(409); }
    else if(field=="Level" && val>=1 && val<=100) z.brightness=val;
    else if(field=="Mode" && val<=3) z.mode=val;
    else return state(400);
  }
  state();
}
void begin() {
  Serial.begin(115200);
  s1.begin(); s2.begin(); s3.begin();
  pwmOK=ledcAttach(RED_PIN,4000,8) && ledcAttach(GREEN_PIN,4000,8) && ledcAttach(BLUE_PIN,4000,8);
  FastLED.addLeds<WS2812B,DATA_PIN,GRB>(pixels,PIXELS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5,CHAIN_MA);
  blackout();
  analogReadResolution(12);
  analogSetPinAttenuation(BAT_PIN,ADC_11db);
  delay(40);
  IPAddress ip(192,168,4,1);
  WiFi.mode(WIFI_AP);
  online=WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0)) && WiFi.softAP(SSID,PASSWORD);
  if(online) {
    const char* headers[]={"X-Saber"};
    http.collectHeaders(headers,1);
    http.on("/",HTTP_GET,[](){http.sendHeader("Cache-Control","no-store"); http.send_P(200,"text/html; charset=utf-8",PANEL);});
    http.on("/state",HTTP_GET,[](){state();});
    http.on("/set",HTTP_POST,change);
    http.begin();
    Serial.println("http://192.168.4.1/");
  } else Serial.println("AP failed");
  sample(millis());
  Serial.printf("BAT %u mV, PWM %d\n",(unsigned)mv,pwmOK);
  if(ready()) {
    int n=PIXELS<10 ? PIXELS : 10;
    for(int i=0;i<(percent()*n+99)/100;++i)
      pixels[i]=percent()>50 ? CRGB(0,255,0) : percent()>20 ? CRGB(255,120,0) : CRGB(255,0,0);
    FastLED.setBrightness(20);
    FastLED.show();
    gaugeAt=millis(); gauge=true;
  }
}
void tick() {
  uint32_t now=millis();
  if(now-lastSample>=250) { lastSample=now; sample(now); }
  if(s1.click(now)) power(blade,!blade.on);
  if(s2.click(now)) cycle();
  if(s3.click(now)) power(chain,!chain.on);
  now=millis();
  if(now-lastFrame>=20) { lastFrame=now; frame(now); }
  if(online) http.handleClient();
  delay(1);
}
}
