#include <SDL2/SDL.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static const int W=1920,H=1080;
static SDL_Window* win=nullptr;
static SDL_Renderer* ren=nullptr;
static SDL_Joystick* joy=nullptr;
static int activeTab=0,cardIndex=0,detailFocus=0;
static float scrollX=0,tabBarX=0,tabBarW=0,modalT=0;
static bool detailOpen=false,searchOpen=false,running=true;
static std::string queryText;

struct Title{const char*name;const char*platform;const char*genre;const char*sizeLabel;const char*summary;int tone;bool fav;};
static std::vector<Title> titles={
 {"NEXUS HOME LAB","PS4","HOMEBREW","1.4 GB","HUB NATIVO E EXPERIMENTOS DA COMUNIDADE",0,false},
 {"PIXEL FRONTIER","PS4","OPEN SOURCE","3.2 GB","ACAO E EXPLORACAO EM CODIGO ABERTO",1,false},
 {"EMERALD STRIKE","PS4","ARCADE","820 MB","PARTIDAS RAPIDAS COM FOCO EM 1080P",2,false},
 {"SHADOW CIRCUIT","PS2","RACING","2.1 GB","PISTAS NOTURNAS E CONTROLE PRECISO",3,false},
 {"GREEN HORIZON","PS2","ADVENTURE","2.7 GB","CAMPANHA CLASSICA COM RITMO LIMPO",0,false},
 {"IRON PACK","PS2","ACTION","1.9 GB","MISSOES CURTAS E RESPOSTA DIRETA",1,false},
 {"ORBITAL ARCADE","PS1","RETRO","410 MB","UTILITARIOS E CLASSICOS DE BAIXA LATENCIA",2,false},
 {"INDIE SPARK","PS1","INDIE","540 MB","PROJETOS AUTORAIS PARA SESSOES RAPIDAS",3,false}
};
struct Glyph{char c;uint8_t r[7];};
static const Glyph font[]={
{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,18,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},{'-',{0,0,0,31,0,0,0}},{'.',{0,0,0,0,0,12,12}},{':',{0,12,12,0,12,12,0}},{'/',{1,2,2,4,8,8,16}},{'!',{4,4,4,4,4,0,4}},{'?',{14,17,1,2,4,0,4}},{'+',{0,4,4,31,4,4,0}},{' ',{0,0,0,0,0,0,0}}
};
static float lerp(float a,float b,float t){return a+(b-a)*t;}
static void color(int r,int g,int b,int a=255){SDL_SetRenderDrawBlendMode(ren,a<255?SDL_BLENDMODE_BLEND:SDL_BLENDMODE_NONE);SDL_SetRenderDrawColor(ren,r,g,b,a);}
static void fill(int x,int y,int w,int h,int r,int g,int b,int a=255){color(r,g,b,a);SDL_Rect q={x,y,w,h};SDL_RenderFillRect(ren,&q);}
static void outline(int x,int y,int w,int h,int r,int g,int b){color(r,g,b);SDL_Rect q={x,y,w,h};SDL_RenderDrawRect(ren,&q);}
static const uint8_t* glyph(char c){c=(char)std::toupper((unsigned char)c);for(const auto&g:font)if(g.c==c)return g.r;return font[sizeof(font)/sizeof(font[0])-1].r;}
static int textWidth(const char*s,int z){int n=(int)std::strlen(s);return n? n*6*z-z:0;}
static void text(const char*s,int x,int y,int z,int r,int g,int b,int a=255){color(r,g,b,a);for(;*s;s++,x+=6*z){const uint8_t*rows=glyph(*s);for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(rows[yy]&(1<<(4-xx))){SDL_Rect p={x+xx*z,y+yy*z,z,z};SDL_RenderFillRect(ren,&p);}}}
static void stroke(int x,int y,int w,int h,int t,int r,int g,int b){for(int i=0;i<t;i++){fill(x+i,y+i,w-2*i,1,r,g,b);fill(x+i,y+h-1-i,w-2*i,1,r,g,b);fill(x+i,y+i,1,h-2*i,r,g,b);fill(x+w-1-i,y+i,1,h-2*i,r,g,b);}}
static bool matches(const Title&t){if(activeTab==0&&strcmp(t.platform,"PS4"))return false;if(activeTab==1&&strcmp(t.platform,"PS2"))return false;if(activeTab==2&&strcmp(t.platform,"PS1"))return false;if(activeTab==3&&!t.fav)return false;if(!queryText.empty()){std::string n=t.name,g=t.genre,p=t.platform;for(char&c:n)c=(char)toupper((unsigned char)c);for(char&c:g)c=(char)toupper((unsigned char)c);for(char&c:p)c=(char)toupper((unsigned char)c);if(n.find(queryText)==std::string::npos&&g.find(queryText)==std::string::npos&&p.find(queryText)==std::string::npos)return false;}return true;}
static std::vector<int> indices(){std::vector<int>v;for(int i=0;i<(int)titles.size();i++)if(matches(titles[i]))v.push_back(i);if(v.empty())for(int i=0;i<(int)titles.size();i++)v.push_back(i);return v;}
static void poster(const Title&t,int x,int y,int w,int h,bool active){
 int br[4]={14,13,17,12},bg[4]={19,22,20,17},bb[4]={17,19,18,16};int tone=t.tone;
 for(int yy=0;yy<h;yy++){float k=(float)yy/std::max(1,h);fill(x,y+yy,w,1,(int)lerp(br[tone]+10,8,k),(int)lerp(bg[tone]+18,11,k),(int)lerp(bb[tone]+14,10,k));}
 fill(x,y+h-78,w,78,7,10,9,215);fill(x+20,y+20,66,30,10,15,13,220);stroke(x+20,y+20,66,30,1,active?34:58,active?197:86,active?138:74);
 text(t.platform,x+33,y+28,2,active?110:185,active?231:204,active?183:195);if(t.fav)text("FAV",x+w-64,y+28,2,52,211,153);
 int z=std::max(5,std::min(w,h)/36);char initial[2]={t.name[0],0};text(initial,x+(w-textWidth(initial,z))/2,y+(h-7*z)/2-12,z,active?34:26,active?197:78,active?138:66,active?170:120);
 text(t.genre,x+20,y+h-62,2,130,168,150);text(t.name,x+20,y+h-34,2,240,247,243);
}
static void render(){
 fill(0,0,W,H,9,12,11);fill(0,0,W,88,12,16,14);fill(0,87,W,1,26,36,31);
 text("INFINITY",80,32,3,242,248,245);text("NEXUS",296,38,2,34,197,138);
 const char*tabs[4]={"PS4","PS2","PS1","FAVORITOS"};int tx=540;float targetX=(float)tx,targetW=90;
 for(int i=0;i<4;i++){int tw=textWidth(tabs[i],2);bool s=activeTab==i;if(s){targetX=(float)(tx-14);targetW=(float)(tw+28);}text(tabs[i],tx,36,2,s?245:138,s?250:154,s?247:146);tx+=tw+56;}
 if(tabBarW==0){tabBarX=targetX;tabBarW=targetW;}tabBarX=lerp(tabBarX,targetX,.22f);tabBarW=lerp(tabBarW,targetW,.22f);fill((int)tabBarX,84,(int)tabBarW,4,34,197,138);
 std::string sl=searchOpen?("BUSCAR: "+queryText+"_"):(queryText.empty()?"BUSCAR":"FILTRO: "+queryText);int sw=std::max(220,textWidth(sl.c_str(),2)+32);fill(W-80-sw,22,sw,44,18,25,22);stroke(W-80-sw,22,sw,44,1,searchOpen?34:44,searchOpen?197:62,searchOpen?138:54);text(sl.c_str(),W-64-sw,36,2,searchOpen?110:185,searchOpen?231:202,searchOpen?183:194);
 std::vector<int>list=indices();if(list.empty())list.push_back(0);cardIndex=std::max(0,std::min(cardIndex,(int)list.size()-1));Title&hero=titles[list[cardIndex]];
 int hx=80,hy=126,hw=W-160,hh=360;fill(hx,hy,hw,hh,13,18,16);outline(hx,hy,hw,hh,28,39,34);text(hero.platform,hx+56,hy+46,2,34,197,138);text(hero.genre,hx+132,hy+46,2,130,152,142);text(hero.sizeLabel,hx+295,hy+46,2,130,152,142);text(hero.name,hx+56,hy+96,4,246,250,248);text(hero.summary,hx+56,hy+162,2,168,184,176);
 fill(hx+56,hy+244,240,54,22,128,92);text("ABRIR",hx+136,hy+262,2,244,252,248);fill(hx+318,hy+244,240,54,20,28,24);outline(hx+318,hy+244,240,54,52,72,62);text(hero.fav?"NOS FAVORITOS":"FAVORITAR",hx+356,hy+262,2,195,214,205);poster(hero,hx+hw-470,hy+36,420,hh-72,true);
 text("CATALOGO",80,528,2,165,182,174);char count[32];snprintf(count,sizeof(count),"%d / %d",cardIndex+1,(int)list.size());text(count,W-80-textWidth(count,2),528,2,118,138,129);
 int cw=360,ch=340,gap=28;float wanted=std::max(0.0f,(float)(cardIndex*(cw+gap)-520));scrollX=lerp(scrollX,wanted,.18f);
 for(size_t i=0;i<list.size();i++){int x=80-(int)scrollX+(int)i*(cw+gap),y=576;bool active=(int)i==cardIndex;if(active)y-=8;if(x+cw<0||x>W)continue;poster(titles[list[i]],x,y,cw,ch,active);if(active)stroke(x-2,y-2,cw+4,ch+4,2,34,197,138);}
 fill(0,H-56,W,56,12,16,14);fill(0,H-56,W,1,26,36,31);text("L1/R1  ABAS    DPAD  NAVEGAR    X  ABRIR    O  VOLTAR    S  BUSCAR",80,H-36,2,124,142,134);
 modalT=lerp(modalT,detailOpen?1.0f:0.0f,.22f);if(modalT>.03f){int a=(int)(modalT*225);fill(0,0,W,H,6,9,8,a);int mx=220,my=160,mw=W-440,mh=H-320;fill(mx,my,mw,mh,13,18,16,std::min(255,a+25));outline(mx,my,mw,mh,46,68,58);poster(hero,mx+52,my+52,420,mh-104,true);int rx=mx+524;text(hero.platform,rx,my+64,2,34,197,138);text(hero.genre,rx+82,my+64,2,135,156,146);text(hero.sizeLabel,rx+250,my+64,2,135,156,146);text(hero.name,rx,my+114,4,246,250,248);text(hero.summary,rx,my+184,2,178,196,188);text(hero.fav?"FAVORITADO":"NAO FAVORITADO",rx,my+266,2,hero.fav?52:138,hero.fav?211:156,hero.fav?153:147);
 bool f0=detailFocus==0,f1=detailFocus==1;fill(rx,my+mh-134,300,62,f0?22:20,f0?128:28,f0?92:24);if(f0)outline(rx,my+mh-134,300,62,52,211,153);text(hero.fav?"REM FAVORITO":"ADD FAVORITO",rx+42,my+mh-113,2,244,252,248);fill(rx+328,my+mh-134,220,62,f1?30:18,f1?44:25,f1?37:22);outline(rx+328,my+mh-134,220,62,52,72,62);text("FECHAR",rx+394,my+mh-113,2,215,228,222);}
 SDL_RenderPresent(ren);
}
static void stepCard(int d){std::vector<int>v=indices();cardIndex=(cardIndex+d+(int)v.size())%(int)v.size();}
static void switchTab(int d){activeTab=(activeTab+d+4)%4;cardIndex=0;scrollX=0;}
static void confirm(){std::vector<int>v=indices();if(!detailOpen){detailFocus=0;detailOpen=true;return;}if(detailFocus==0)titles[v[cardIndex]].fav=!titles[v[cardIndex]].fav;else detailOpen=false;}
static void cancel(){if(searchOpen){searchOpen=false;SDL_StopTextInput();}else if(detailOpen)detailOpen=false;else running=false;}
static void event(SDL_Event&e){
 if(e.type==SDL_QUIT){running=false;return;}
 if(searchOpen&&e.type==SDL_TEXTINPUT){for(const char*p=e.text.text;*p&&queryText.size()<16;p++)queryText.push_back((char)toupper((unsigned char)*p));cardIndex=0;scrollX=0;return;}
 if(e.type==SDL_KEYDOWN&&!e.key.repeat){if(searchOpen&&e.key.keysym.sym==SDLK_BACKSPACE){if(!queryText.empty())queryText.pop_back();return;}switch(e.key.keysym.sym){case SDLK_RIGHT:case SDLK_d:if(detailOpen)detailFocus=1;else stepCard(1);break;case SDLK_LEFT:case SDLK_a:if(detailOpen)detailFocus=0;else stepCard(-1);break;case SDLK_q:switchTab(-1);break;case SDLK_e:switchTab(1);break;case SDLK_s:searchOpen=!searchOpen;if(searchOpen)SDL_StartTextInput();else SDL_StopTextInput();break;case SDLK_RETURN:case SDLK_SPACE:confirm();break;case SDLK_ESCAPE:case SDLK_BACKSPACE:cancel();break;}}
 if(e.type==SDL_JOYHATMOTION){if(e.jhat.value&SDL_HAT_RIGHT){if(detailOpen)detailFocus=1;else stepCard(1);}if(e.jhat.value&SDL_HAT_LEFT){if(detailOpen)detailFocus=0;else stepCard(-1);}if(e.jhat.value&SDL_HAT_UP)switchTab(-1);if(e.jhat.value&SDL_HAT_DOWN)switchTab(1);}
 if(e.type==SDL_JOYBUTTONDOWN){if(e.jbutton.button==0)confirm();else if(e.jbutton.button==1)cancel();else if(e.jbutton.button==4)switchTab(-1);else if(e.jbutton.button==5)switchTab(1);else if(e.jbutton.button==14){if(detailOpen)detailFocus=1;else stepCard(1);}else if(e.jbutton.button==13){if(detailOpen)detailFocus=0;else stepCard(-1);}}
}
int main(int argc,char**argv){(void)argc;(void)argv;if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER)!=0)return 1;win=SDL_CreateWindow("Nexus-Store",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,0);if(!win){SDL_Quit();return 2;}SDL_Surface*s=SDL_GetWindowSurface(win);ren=SDL_CreateSoftwareRenderer(s);if(!ren){SDL_DestroyWindow(win);SDL_Quit();return 3;}if(SDL_NumJoysticks()>0)joy=SDL_JoystickOpen(0);while(running){SDL_Event e;while(SDL_PollEvent(&e))event(e);render();SDL_UpdateWindowSurface(win);SDL_Delay(16);}if(joy)SDL_JoystickClose(joy);SDL_DestroyRenderer(ren);SDL_DestroyWindow(win);SDL_Quit();return 0;}
