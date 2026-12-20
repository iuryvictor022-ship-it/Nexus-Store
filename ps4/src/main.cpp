#include <SDL2/SDL.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

static const int W=1920,H=1080;
static SDL_Window* window=nullptr;
static SDL_Renderer* renderer=nullptr;
static SDL_Joystick* pad=nullptr;
static bool running=true,details=false,searching=false;
static int tab=0,selected=0,detailButton=0;
static std::string query;
struct Item{const char* title;const char* system;const char* genre;const char* size;const char* about;int art;bool favorite;};
static std::vector<Item> items={
 {"NEXUS HOME LAB","PS4","HOMEBREW","1.4 GB","Ferramentas e experiencias da comunidade.",0,false},
 {"PIXEL FRONTIER","PS4","OPEN SOURCE","3.2 GB","Projeto independente de codigo aberto.",1,false},
 {"EMERALD STRIKE","PS4","ARCADE","820 MB","Acao arcade para partidas rapidas.",2,false},
 {"SHADOW CIRCUIT","PS2","RACING","2.1 GB","Corridas classicas em cenarios noturnos.",3,false},
 {"GREEN HORIZON","PS2","ADVENTURE","2.7 GB","Uma aventura classica da comunidade.",4,false},
 {"IRON PACK","PS2","ACTION","1.9 GB","Colecao de projetos e utilitarios.",5,false},
 {"ORBITAL ARCADE","PS1","RETRO","410 MB","Experiencias retro e projetos autorais.",6,false},
 {"INDIE SPARK","PS1","INDIE","540 MB","Jogos independentes em destaque.",7,false}
};
struct G{char c;unsigned char r[7];};
static const G font[]={
{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,18,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},{'-',{0,0,0,31,0,0,0}},{'.',{0,0,0,0,0,12,12}},{':',{0,12,12,0,12,12,0}},{'/',{1,2,2,4,8,8,16}},{' ',{0,0,0,0,0,0,0}}
};
static void color(int r,int g,int b,int a=255){SDL_SetRenderDrawBlendMode(renderer,a<255?SDL_BLENDMODE_BLEND:SDL_BLENDMODE_NONE);SDL_SetRenderDrawColor(renderer,r,g,b,a);}
static void box(int x,int y,int w,int h,int r,int g,int b,int a=255){if(w<1||h<1)return;color(r,g,b,a);SDL_Rect q={x,y,w,h};SDL_RenderFillRect(renderer,&q);}
static void border(int x,int y,int w,int h,int r,int g,int b){color(r,g,b);SDL_Rect q={x,y,w,h};SDL_RenderDrawRect(renderer,&q);}
static void ln(int x,int y,int X,int Y,int r,int g,int b,int a=255){color(r,g,b,a);SDL_RenderDrawLine(renderer,x,y,X,Y);}
static const unsigned char* glyph(char c){c=(char)toupper((unsigned char)c);for(const auto&g:font)if(g.c==c)return g.r;return font[sizeof(font)/sizeof(font[0])-1].r;}
static int width(const char*s,int z){int n=(int)strlen(s);return n?n*6*z-z:0;}
static void label(const char*s,int x,int y,int z,int r,int g,int b){color(r,g,b);for(;*s;s++,x+=6*z){const unsigned char*p=glyph(*s);for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(p[j]&(1<<(4-i)))box(x+i*z,y+j*z,z,z,r,g,b);}}
static void circle(int cx,int cy,int rad,int r,int g,int b,int a=255){color(r,g,b,a);for(int y=-rad;y<=rad;y++){int x=(int)sqrt((double)rad*rad-y*y);SDL_RenderDrawLine(renderer,cx-x,cy+y,cx+x,cy+y);}}
static void gradient(int x,int y,int w,int h,int r,int g,int b,int R,int Gc,int B){for(int i=0;i<h;i++){float t=(float)i/(h>1?h-1:1);box(x,y+i,w,1,(int)(r+(R-r)*t),(int)(g+(Gc-g)*t),(int)(b+(B-b)*t));}}
static std::vector<int> filtered(){std::vector<int> v;for(int i=0;i<(int)items.size();i++){Item&a=items[i];bool ok=tab==3?a.favorite:(tab==0?!strcmp(a.system,"PS4"):tab==1?!strcmp(a.system,"PS2"):!strcmp(a.system,"PS1"));if(!ok)continue;if(!query.empty()){std::string n=a.title;for(char&c:n)c=(char)toupper((unsigned char)c);if(n.find(query)==std::string::npos)continue;}v.push_back(i);}return v;}
static void artwork(const Item&a,int x,int y,int w,int h,bool active){
 int c[8][3]={{12,78,53},{22,55,103},{112,52,35},{44,39,77},{49,91,55},{91,68,39},{32,67,99},{91,43,83}};
 int r=c[a.art][0],g=c[a.art][1],b=c[a.art][2];gradient(x,y,w,h,r+14,g+16,b+20,5,9,10);
 if(a.art==0){circle(x+w/2,y+h/2,w/3,20,145,91,140);circle(x+w/2,y+h/2,w/4,7,28,20);ln(x+w/4,y+h/5,x+w*3/4,y+h*4/5,132,236,173,230);ln(x+w*3/4,y+h/5,x+w/4,y+h*4/5,55,180,120,220);}
 else if(a.art==1){for(int i=0;i<7;i++)ln(x+30+i*40,y+h/5,x+120+i*30,y+h*4/5,60+i*4,130+i*7,205,140);circle(x+w*2/3,y+h/3,w/6,40,112,177,150);}
 else if(a.art==2){circle(x+w/2,y+h/2,w/3,190,85,52,160);circle(x+w/2,y+h/2,w/4,25,16,14);ln(x+w/5,y+h*3/4,x+w*4/5,y+h/4,237,161,91,230);}
 else if(a.art==3){for(int i=0;i<6;i++)ln(x+18,y+h/5+i*34,x+w-18,y+h/5+i*34,80,76,135,110);circle(x+w*2/3,y+h/2,w/4,105,76,171,145);}
 else if(a.art==4){circle(x+w/2,y+h/2,w/3,85,155,83,120);circle(x+w/2,y+h/2,w/5,16,42,24);ln(x+w/5,y+h*4/5,x+w*4/5,y+h/5,157,202,116,220);}
 else if(a.art==5){for(int i=0;i<5;i++)box(x+30+i*58,y+h/4+i*17,80,h/3,115,91,55,75);ln(x+w/4,y+h/5,x+w*3/4,y+h*4/5,203,157,91,220);}
 else if(a.art==6){circle(x+w/2,y+h/2,w/3,59,125,177,130);circle(x+w/2,y+h/2,w/5,8,18,33);for(int i=0;i<4;i++)ln(x+20,y+h/3+i*30,x+w-20,y+h/3+i*30,91,149,199,120);}
 else {circle(x+w/2,y+h/2,w/3,156,76,145,120);ln(x+w/4,y+h/4,x+w*3/4,y+h*3/4,228,139,201,220);ln(x+w*3/4,y+h/4,x+w/4,y+h*3/4,228,139,201,220);}
 gradient(x,y+h*2/3,w,h/3,0,0,0,7,10,9);
 box(x+18,y+18,70,25,8,20,15,220);label(a.system,x+29,y+26,1,213,236,222);
 label(a.genre,x+20,y+h-62,1,162,194,177);label(a.title,x+20,y+h-39,2,246,249,246);
 if(active){border(x-3,y-3,w+6,h+6,77,230,155);box(x+20,y+h-7,w-40,3,77,230,155);}
}
static void sidebar(){
 box(0,0,270,H,11,17,14);box(269,0,1,H,32,46,39);
 box(38,38,44,44,17,112,75);ln(48,70,48,49,231,255,239);ln(48,49,72,70,231,255,239);ln(72,70,72,49,231,255,239);
 label("NEXUS",96,43,2,245,249,246);label("STORE",96,62,1,112,174,139);
 label("BIBLIOTECA",38,148,1,101,128,113);
 const char* names[4]={"PS4","PS2","PS1","FAVORITOS"};
 for(int i=0;i<4;i++){int y=184+i*66;if(tab==i){box(20,y-14,220,48,20,44,33);box(20,y-14,3,48,65,221,145);}label(names[i],43,y,2,tab==i?242:132,tab==i?249:153,tab==i?244:143);}
 label("SUA COLECAO",38,520,1,101,128,113);label("CATALOGO",38,555,1,170,193,180);
 label("NEXUS STORE",38,982,1,130,158,143);label("VERSAO 1.01",38,1004,1,87,111,99);
}
static void render(){
 box(0,0,W,H,8,12,10);sidebar();
 // Header
 label("DESCUBRA",320,54,2,239,246,241);
 label("Uma biblioteca feita para explorar.",320,82,1,137,158,145);
 box(1480,40,360,48,18,26,22);border(1480,40,360,48,40,56,47);
 label(searching?"BUSCAR:":"PESQUISAR",1502,58,1,searching?112:144,searching?226:163,searching?169:151);
 if(!query.empty())label(query.c_str(),1605,58,1,235,244,238);
 box(320,132,1520,1,29,42,35);
 auto v=filtered();if(v.empty()){for(int i=0;i<(int)items.size();i++)v.push_back(i);}selected=std::max(0,std::min(selected,(int)v.size()-1));
 Item&hero=items[v[selected]];
 // Featured editorial panel
 gradient(320,164,1520,370,18,56,39,11,24,19);
 circle(1530,330,210,18,104,67,80);circle(1530,330,150,13,53,37,140);
 ln(1310,190,1700,490,67,159,111,170);ln(1710,180,1350,500,45,125,84,140);
 box(356,198,100,28,28,112,76);label("EM DESTAQUE",369,207,1,237,249,241);
 label(hero.system,356,265,1,133,211,164);label(hero.genre,430,265,1,133,165,146);
 label(hero.title,356,315,4,249,251,248);
 label(hero.about,356,378,1,185,203,191);
 box(356,438,174,48,62,184,119);label("VER DETALHES",375,456,1,250,255,251);
 label("CONTEUDO DEMONSTRATIVO",1540,478,1,140,183,157);
 // Catalogue
 label("EXPLORE A BIBLIOTECA",320,584,2,231,240,233);
 label("Use o controle para navegar",320,612,1,120,145,131);
 char count[24];snprintf(count,sizeof(count),"%d ITENS",(int)v.size());label(count,1710,590,1,128,157,139);
 int cw=276,ch=330,gap=22;int start=320;
 for(int i=0;i<(int)v.size();i++){int x=start+i*(cw+gap);if(x>1840)break;artwork(items[v[i]],x,664,cw,ch,i==selected);}
 // footer
 box(270,1032,1650,48,11,16,13);box(270,1031,1650,1,29,42,35);
 label("L1 / R1  ABAS",320,1050,1,128,151,136);label("D-PAD  NAVEGAR",540,1050,1,128,151,136);label("X  DETALHES",800,1050,1,128,151,136);label("O  VOLTAR",1010,1050,1,128,151,136);label("S  PESQUISAR",1190,1050,1,128,151,136);
 if(details){box(0,0,W,H,0,0,0,210);box(260,135,1400,810,15,24,19);border(260,135,1400,810,52,78,62);artwork(hero,310,190,470,650,true);label(hero.title,835,225,3,246,250,247);label(hero.system,835,285,1,117,208,151);label(hero.genre,930,285,1,147,173,155);label(hero.about,835,340,1,194,207,198);label(hero.size,835,390,1,143,165,150);
 box(835,720,250,60,detailButton==0?54:25,detailButton==0?155:39,detailButton==0?101:31);label(hero.favorite?"REMOVER FAVORITO":"ADICIONAR FAVORITO",853,743,1,244,250,246);
 box(1110,720,170,60,detailButton==1?54:25,detailButton==1?155:39,detailButton==1?101:31);label("FECHAR",1160,743,1,244,250,246);
 label("CATALOGO ILUSTRATIVO - LINKS E DISPONIBILIDADE SERAO CONFIGURADOS",835,830,1,124,148,133);}
 SDL_RenderPresent(renderer);
}
static void move(int d){auto v=filtered();if(v.empty())return;selected=(selected+d+(int)v.size())%(int)v.size();}
static void changeTab(int d){tab=(tab+d+4)%4;selected=0;}
static void confirm(){if(!details){details=true;detailButton=0;return;}auto v=filtered();if(v.empty())return;if(detailButton==0)items[v[selected]].favorite=!items[v[selected]].favorite;else details=false;}
static void back(){if(searching){searching=false;SDL_StopTextInput();}else if(details)details=false;else running=false;}
static void handle(SDL_Event&e){
 if(e.type==SDL_QUIT){running=false;return;}
 if(searching&&e.type==SDL_TEXTINPUT){for(const char*p=e.text.text;*p&&query.size()<18;p++)query.push_back((char)toupper((unsigned char)*p));selected=0;return;}
 if(e.type==SDL_KEYDOWN&&!e.key.repeat){SDL_Keycode k=e.key.keysym.sym;if(searching&&k==SDLK_BACKSPACE){if(!query.empty())query.pop_back();return;}
 switch(k){case SDLK_RIGHT:case SDLK_d:if(details)detailButton=1;else move(1);break;case SDLK_LEFT:case SDLK_a:if(details)detailButton=0;else move(-1);break;case SDLK_q:changeTab(-1);break;case SDLK_e:changeTab(1);break;case SDLK_s:searching=!searching;if(searching)SDL_StartTextInput();else SDL_StopTextInput();break;case SDLK_RETURN:case SDLK_SPACE:confirm();break;case SDLK_ESCAPE:case SDLK_BACKSPACE:back();break;}}
 if(e.type==SDL_JOYHATMOTION){if(e.jhat.value&SDL_HAT_RIGHT){if(details)detailButton=1;else move(1);}if(e.jhat.value&SDL_HAT_LEFT){if(details)detailButton=0;else move(-1);}if(e.jhat.value&SDL_HAT_UP)changeTab(-1);if(e.jhat.value&SDL_HAT_DOWN)changeTab(1);}
 if(e.type==SDL_JOYBUTTONDOWN){if(e.jbutton.button==0)confirm();else if(e.jbutton.button==1)back();else if(e.jbutton.button==4)changeTab(-1);else if(e.jbutton.button==5)changeTab(1);else if(e.jbutton.button==14){if(details)detailButton=1;else move(1);}else if(e.jbutton.button==13){if(details)detailButton=0;else move(-1);}}
}
int main(int argc,char**argv){(void)argc;(void)argv;if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER)!=0)return 1;window=SDL_CreateWindow("Nexus-Store",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,0);if(!window){SDL_Quit();return 2;}SDL_Surface*s=SDL_GetWindowSurface(window);renderer=SDL_CreateSoftwareRenderer(s);if(!renderer){SDL_DestroyWindow(window);SDL_Quit();return 3;}if(SDL_NumJoysticks()>0)pad=SDL_JoystickOpen(0);while(running){SDL_Event e;while(SDL_PollEvent(&e))handle(e);render();SDL_UpdateWindowSurface(window);SDL_Delay(16);}if(pad)SDL_JoystickClose(pad);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 0;}
