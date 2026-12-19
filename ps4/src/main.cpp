#include <SDL2/SDL.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>

static const int W=1920, H=1080;
static SDL_Window* win=nullptr;
static SDL_Renderer* ren=nullptr;
static SDL_Joystick* joy=nullptr;
static int selected=0, tab=0;
static bool details=false, favorite[4]={false,false,false,false}, running=true;

struct Glyph { char c; uint8_t r[7]; };
static const Glyph font[]={
{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},
{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},
{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},
{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},
{'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,18,18,12}},
{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},
{'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},
{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},
{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},
{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},
{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},
{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},
{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},
{'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},
{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},
{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},
{'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},
{'-',{0,0,0,31,0,0,0}},{'.',{0,0,0,0,0,12,12}},
{':',{0,12,12,0,12,12,0}},{'/',{1,2,2,4,8,8,16}},
{'!',{4,4,4,4,4,0,4}},{'?',{14,17,1,2,4,0,4}},
{'+',{0,4,4,31,4,4,0}},{' ',{0,0,0,0,0,0,0}}
};
static const uint8_t* glyph(char c){
 c=(char)std::toupper((unsigned char)c);
 for(const auto& g:font) if(g.c==c) return g.r;
 return font[sizeof(font)/sizeof(font[0])-1].r;
}
static void color(int r,int g,int b,int a=255){SDL_SetRenderDrawColor(ren,r,g,b,a);}
static void rect(int x,int y,int w,int h,int r,int g,int b){
 color(r,g,b); SDL_Rect q{x,y,w,h}; SDL_RenderFillRect(ren,&q);
}
static void outline(int x,int y,int w,int h,int r,int g,int b){
 color(r,g,b); SDL_Rect q{x,y,w,h}; SDL_RenderDrawRect(ren,&q);
}
static void text(const char* s,int x,int y,int scale,int r,int g,int b){
 color(r,g,b);
 for(;*s;s++,x+=6*scale){
  const uint8_t* rows=glyph(*s);
  for(int yy=0;yy<7;yy++) for(int xx=0;xx<5;xx++)
   if(rows[yy]&(1<<(4-xx))){SDL_Rect p{x+xx*scale,y+yy*scale,scale,scale};SDL_RenderFillRect(ren,&p);}
 }
}
static void card(int i,int x,int y,const char* tag,const char* title,int cr,int cg,int cb){
 bool active=(selected==i);
 rect(x,y,390,310,13,23,16);
 rect(x+12,y+12,366,176,cr,cg,cb);
 rect(x+12,y+12,366,5,57,242,123);
 text(tag,x+32,y+34,2,225,255,233);
 text("N",x+160,y+63,12,255,255,255);
 text(title,x+26,y+220,3,245,250,246);
 text(favorite[i]?"FAVORITO":"ABRIR DETALHES",x+26,y+270,2,57,242,123);
 outline(x,y,390,310,active?57:45,active?242:66,active?123:51);
 if(active){rect(x+18,y+300,354,5,57,242,123);}
}
static void draw(){
 color(5,10,7); SDL_RenderClear(ren);
 rect(0,0,W,8,57,242,123);
 text("NEXUS",72,48,5,245,255,247); text("STORE",252,48,5,57,242,123);
 text("PS4 HOMEbrew EDITION",72,100,2,140,165,148);
 text("NEXUS ONLINE",1600,65,2,57,242,123);
 rect(70,145,1780,2,35,59,42);
 const char* tabs[]={"INICIO","EXPLORAR","FAVORITOS"};
 for(int i=0;i<3;i++){text(tabs[i],75+i*230,185,3,tab==i?57:145,tab==i?242:160,tab==i?123:150);}
 text("SUA CENTRAL GAMER",75,280,2,57,242,123);
 text("JOGUE. EXPLORE. CONECTE.",75,325,6,245,250,246);
 text("CATALOGO DE HOMEbrew E PROJETOS AUTORIZADOS",75,390,2,155,175,160);
 card(0,75,500,"HOMEbrew","HOMEbrew LAB",26,79,43);
 card(1,495,500,"OPEN SOURCE","PIXEL QUEST",26,70,82);
 card(2,915,500,"GRATUITO","INDIE GREEN",73,43,91);
 card(3,1335,500,"FERRAMENTAS","DEV STATION",69,75,32);
 rect(75,890,1770,1,35,59,42);
 text("D-PAD / ANALOGICO: NAVEGAR",75,925,2,140,160,146);
 text("X: SELECIONAR",75,965,2,57,242,123);
 text("O: VOLTAR",420,965,2,140,160,146);
 text("VERSAO NATIVA INICIAL - CATALOGO DEMONSTRATIVO",75,1020,1,100,120,108);
 if(details){
  rect(0,0,W,H,2,6,4);
  rect(420,250,1080,570,13,25,17);
  outline(420,250,1080,570,57,242,123);
  text("NEXUS GAME PROFILE",485,310,2,57,242,123);
  const char* names[]={"HOMEbrew LAB","PIXEL QUEST","INDIE GREEN","DEV STATION"};
  text(names[selected],485,385,5,245,250,246);
  text("PROJETO COMUNITARIO - FICHA DE DEMONSTRACAO",485,485,2,175,190,180);
  text("FONTES OFICIAIS SERAO ADICIONADAS APOS VALIDACAO",485,535,2,175,190,180);
  text(favorite[selected]?"FAVORITO: SIM":"FAVORITO: NAO",485,625,3,57,242,123);
  text("X: ALTERNAR FAVORITO",485,710,2,245,250,246);
  text("O: FECHAR",485,755,2,175,190,180);
 }
 SDL_RenderPresent(ren);
}
static void move(int dx){selected=(selected+dx+4)%4;}
static void activate(){if(details) favorite[selected]=!favorite[selected]; else details=true;}
static void back(){if(details) details=false; else if(tab!=0) tab=0; else running=false;}
static void input(SDL_Event& e){
 if(e.type==SDL_QUIT) running=false;
 if(e.type==SDL_KEYDOWN&&!e.key.repeat){
  switch(e.key.keysym.sym){
   case SDLK_RIGHT: case SDLK_d: move(1);break;
   case SDLK_LEFT: case SDLK_a: move(-1);break;
   case SDLK_UP: tab=(tab+2)%3;break;
   case SDLK_DOWN: tab=(tab+1)%3;break;
   case SDLK_RETURN: case SDLK_SPACE: activate();break;
   case SDLK_ESCAPE: case SDLK_BACKSPACE: back();break;
  }
 }
 if(e.type==SDL_JOYHATMOTION){
  if(e.jhat.value&SDL_HAT_RIGHT) move(1);
  if(e.jhat.value&SDL_HAT_LEFT) move(-1);
  if(e.jhat.value&SDL_HAT_UP) tab=(tab+2)%3;
  if(e.jhat.value&SDL_HAT_DOWN) tab=(tab+1)%3;
 }
 if(e.type==SDL_JOYBUTTONDOWN){
  if(e.jbutton.button==0) activate();
  if(e.jbutton.button==1) back();
  if(e.jbutton.button==13) move(1);
  if(e.jbutton.button==14) move(-1);
 }
}
int main(int argc,char** argv){
 (void)argc;(void)argv;
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER)!=0) return 1;
 win=SDL_CreateWindow("Nexus-Store",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,0);
 if(!win){SDL_Quit();return 2;}
 SDL_Surface* surface=SDL_GetWindowSurface(win);
 ren=SDL_CreateSoftwareRenderer(surface);
 if(!ren){SDL_DestroyWindow(win);SDL_Quit();return 3;}
 if(SDL_NumJoysticks()>0) joy=SDL_JoystickOpen(0);
 while(running){
  SDL_Event e; while(SDL_PollEvent(&e)) input(e);
  draw();
  SDL_UpdateWindowSurface(win);
  SDL_Delay(16);
 }
 if(joy) SDL_JoystickClose(joy);
 SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit();
 return 0;
}