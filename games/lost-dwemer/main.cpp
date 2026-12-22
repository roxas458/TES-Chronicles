#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "Session.hpp"
#include "content/Locale.hpp"
#include <fstream>
#include "graphics/Presentation.hpp"
#include "ui/Widgets.hpp"
#include "platform/Input.hpp"
#include "audio/Sound.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using namespace chronicles;
using lost_dwemer::Session;
namespace {
constexpr float W=800,H=450;
constexpr Color gold{218,178,105},cream{236,222,193},muted{164,173,170};
enum class Screen{Menu,Creation,Play};
enum class Overlay{None,Inventory,Dialogue,Journal,Map,Resonator,Help};
struct Action{Bounds rect;std::function<void()> invoke;};
std::string cut(std::string s,std::size_t n){if(s.size()>n){s.resize(n-3);s+="...";}return s;}
std::string timeText(int m){std::ostringstream o;o<<std::setfill('0')<<std::setw(2)<<m/60<<':'<<std::setw(2)<<m%60;return o.str();}
class Game {
 SDL_Window* window_;
 Canvas canvas_;
 Widgets widgets_;
 PlatformInput input_;
 Sound sound_;
 Pack pack_;
 Locale english_,russian_;
 bool russianUI_=false;
 Session session_;
 Character draft_;
 FixedStep clock_;
 Camera camera_{{},W,H};
 Scene scene_;
 SDL_Texture* terrain_{};
 std::vector<SDL_Texture*> sprites_;
 std::vector<SDL_Texture*> minimaps_;
 std::filesystem::path saveFile_;
 std::vector<Action> actions_;
 Screen screen_=Screen::Menu;
 Overlay overlay_=Overlay::None;
 bool running_=true,editing_=false;
 unsigned field_=0,selected_=0;
 std::string notice_;
 bool touchMode_=false;
 int menuOption_=0;
 public:
 Game(SDL_Window* w,SDL_Renderer* r):window_(w),canvas_(r),widgets_(canvas_){}
 ~Game(){for(auto* thumbnail:minimaps_)if(thumbnail)SDL_DestroyTexture(thumbnail);}
 bool init(const std::string& base,std::string& error,bool useSaveSlot=true){
  if(!pack_.load(std::filesystem::path(base)/"assets",error)||!session_.initialize(pack_,draft_,error))return false;
  {std::ifstream en(pack_.root/"ui_en.txt"),ru(pack_.root/"ui_ru.txt");if(!english_.load(en)||!russian_.load(ru)){error="Invalid UI locale";return false;}}
  if(!canvas_.init(base+"assets/")){error="Missing shared UI assets";return false;}
  terrain_=canvas_.sheet(base+"assets/terrain.bmp",true);
  std::error_code fileError;
  if(std::filesystem::is_regular_file(pack_.root/"decor.bmp",fileError))canvas_.setDecor(canvas_.sheet(base+"assets/decor.bmp"));
  for(auto name:{"hero","dwemer","chimer","artisan","automaton"})sprites_.push_back(canvas_.sheet(base+"assets/"+name+".bmp"));
  if(!Canvas::atlasCell(terrain_,AtlasKind::Terrain)||
     !std::all_of(sprites_.begin(),sprites_.end(),[](auto* atlas){return Canvas::atlasCell(atlas,AtlasKind::Actor)>0;})){
   error="Invalid terrain or actor atlas: expected square 32 or 64 pixel frames";return false;
  }
  for(std::size_t i=0;i<session_.world.count();++i)minimaps_.push_back(canvas_.mapThumbnail(session_.world.region(i).map));
  auto* low=SDL_getenv("CHRONICLES_LOW_FX");canvas_.setLowEffects(low&&std::string_view(low)=="1");
  char* pref=useSaveSlot?SDL_GetPrefPath("Chronicles","LostDwemer"):nullptr;if(pref){saveFile_=std::filesystem::path(pref)/"chronicles-0.12.sav";SDL_free(pref);}
  return true;
 }
 std::string tr(const std::string& id,const std::string& fallback)const{return (russianUI_?russian_:english_).get(id,fallback);}
 void note(std::string s){notice_=std::move(s);}
 void button(Bounds rect,std::string_view text,std::function<void()> fn,bool selected=false,bool enabled=true){
  widgets_.button(rect,text,selected,enabled);if(enabled)actions_.push_back({rect,std::move(fn)});
 }
 void label(float x,float y,std::string_view s,Color c=cream,float scale=1){canvas_.text({x,y},s,c,scale);}
 void heading(float x,float y,std::string_view s){label(x,y,s,gold,1.5f);}
 void panel(std::string_view title){canvas_.panel({56,46,688,348});heading(76,60,title);button({646,58,80,26},tr("close","Close"),[this]{overlay_=Overlay::None;});}
 void open(Overlay o){overlay_=overlay_==o?Overlay::None:o;input_.clear();}
 void newGame(){draft_=Character{};screen_=Screen::Creation;field_=0;editing_=false;notice_.clear();}
 void begin(){
  if(draft_.name.empty()){note("Enter a character name.");return;}
  std::string e;if(!session_.initialize(pack_,draft_,e)){note(e);return;}screen_=Screen::Play;overlay_=Overlay::None;selected_=0;note("Explore the halls. Visit the artisan to begin.");input_.clear();sound_.cue(5);
 }
 void load(){
  std::string e;Session next;if(!next.initialize(pack_,Character{},e)||!next.load(saveFile_,e)){note(e);return;}session_=std::move(next);screen_=Screen::Play;overlay_=Overlay::None;selected_=0;note("Journey restored.");input_.clear();sound_.cue(7);
 }
 void save(){std::string e;if(session_.save(saveFile_,e)){note("Progress saved.");sound_.cue(7);}else note(e);}
 void cycle(int d){
  auto shift=[&](int& n,int count){n=(n+d+count)%count;};
  if(field_==1)shift(draft_.race,int(races.size()));if(field_==2)shift(draft_.gender,int(genders.size()));if(field_==3)shift(draft_.profession,int(classes.size()));if(field_==4)shift(draft_.origin,int(origins.size()));
 }
 void confirmField(){if(field_==0){editing_=true;SDL_StartTextInput(window_);}else if(field_==5)begin();else cycle(1);}
 void stopEdit(){editing_=false;SDL_StopTextInput(window_);}
 bool nearArtisan()const{auto p=session_.councilPosition();return session_.near(p.x,p.y);}
 bool nearTech()const{auto p=session_.resonatorPosition();return session_.near(p.x,p.y);}
 void interact(){
  if(session_.character.health<=0)return;
  if(nearArtisan()){open(Overlay::Dialogue);return;}
  if(nearTech()){open(Overlay::Resonator);return;}
  auto& pop=session_.world.active().population;
  int id=0;float best=48;for(auto& c:pop.citizens){float d=std::hypot(session_.player.x-(c.position.x*32+16),session_.player.y-(c.position.y*32+16));if(d<best){best=d;id=c.id;}}
  if(id&&pop.greet(id)){auto& c=pop.citizens[std::size_t(id-1)];const bool guild=c.faction=="Dwemer Guild";int favor=guild?session_.guildFavor():session_.envoyFavor();
   note(c.name+": "+(favor>=2?(guild?"The Guild remembers your help.":"You have friends among the envoys."):"Welcome, traveler."));sound_.cue(2);}
  else note("No one nearby. Find the artisan or a citizen.");
 }
 void encounter(){
  if(session_.character.health<=0||session_.attackCooldown)return;auto& a=session_.world.active().actor;
  if(!session_.near(a.position.x*32.f+16,a.position.y*32.f+16)){note("No automaton within reach.");return;}
  if(a.encounter(session_.character,session_.bag)){session_.attackCooldown=30;note("Automaton integrity: "+std::to_string(a.vitality));sound_.cue(0);}
  else if(a.reward(session_.bag)){note("Recovered two brass gears.");sound_.cue(8);}
 }
 void spell(int i){if(session_.character.health<=0)return;note(session_.magic.cast(session_.character,Spell(i))?"Spell activated.":"Not enough magicka.");sound_.cue(4+i);}
 void tune(int i){if(!nearTech()||session_.character.health<=0)return;session_.tech().tune(unsigned(i));note(session_.tech().unlocked?"Resonance achieved.":"Tonal frequency adjusted.");sound_.cue(2+i*3);}
 std::vector<std::size_t> councilChoices()const{
  std::vector<std::size_t> result;
  auto state=session_.conditions();const auto& options=session_.dialogue.options();
  for(std::size_t i=0;i<options.size();++i)
   if(session_.dialogue.available(options[i].id,state))result.push_back(i);
  return result;
 }
 void choose(std::size_t option){if(!nearArtisan())return;if(session_.choose(option)){note("Journal updated.");sound_.cue(7);}else note("Could not accept the reward. Check your bag.");}
 void travel(unsigned id){if(session_.travel(id)){overlay_=Overlay::None;input_.clear();note("Arrived at "+pack_.regions[id].name);sound_.cue(5);}}
 void item(char action){
  if(session_.character.health<=0)return;
  auto& r=session_.world.active();auto& b=session_.bag;int i=int(selected_);bool near=nearArtisan(),ok=false;
  switch(action){case 'e':ok=b.equip(i);break;case 'g':ok=transfer(b,r.ground,i,1);break;case 'p':ok=transfer(r.ground,b,i,1);break;
   case 't':ok=near&&transfer(r.chest,b,i,1);break;case 'r':ok=near&&transfer(b,r.chest,i,1);break;case 'b':ok=near&&purchase(b,r.merchant,i,1);break;case 'v':ok=near&&purchase(r.merchant,b,i,1);break;}
  note(ok?"Inventory updated.":"Unavailable, insufficient items or capacity.");if(ok)sound_.cue(3);
 }
 void key(SDL_Keycode k){
  if(k==SDLK_F4&&!editing_){canvas_.setLowEffects(!canvas_.lowEffects());note(canvas_.lowEffects()?"Reduced effects.":"Full atmosphere.");return;}
  if(k==SDLK_F3&&!editing_){russianUI_=!russianUI_;return;}
  if(screen_==Screen::Menu){
   if(k==SDLK_N)newGame();else if(k==SDLK_L)load();else if(k==SDLK_ESCAPE)running_=false;
   else if(k==SDLK_UP||k==SDLK_DOWN)menuOption_=(menuOption_+(k==SDLK_DOWN?1:2))%3;
   else if(k==SDLK_RETURN){if(menuOption_==0)newGame();else if(menuOption_==1)load();else running_=false;}return;
  }
  if(screen_==Screen::Creation){
   if(editing_){if(k==SDLK_ESCAPE||k==SDLK_RETURN)stopEdit();else if(k==SDLK_BACKSPACE&&!draft_.name.empty()){do{auto byte=static_cast<unsigned char>(draft_.name.back());draft_.name.pop_back();if((byte&0xc0)!=0x80)break;}while(!draft_.name.empty());}return;}
   if(k==SDLK_ESCAPE){screen_=Screen::Menu;return;}if(k==SDLK_UP)field_=(field_+5)%6;else if(k==SDLK_DOWN)field_=(field_+1)%6;else if(k==SDLK_LEFT||k==SDLK_RIGHT)cycle(k==SDLK_LEFT?-1:1);else if(k==SDLK_RETURN)confirmField();return;
  }
  if(k==SDLK_ESCAPE){if(overlay_!=Overlay::None)overlay_=Overlay::None;else{screen_=Screen::Menu;menuOption_=0;}input_.clear();return;}
  if(k==SDLK_F5){save();return;}if(k==SDLK_F9){load();return;}
  if(k==SDLK_I){open(Overlay::Inventory);return;}if(k==SDLK_J){open(Overlay::Journal);return;}if(k==SDLK_M){open(Overlay::Map);return;}if(k==SDLK_F1){open(Overlay::Help);return;}if(k==SDLK_F2){sound_.toggle();note(sound_.muted()?"Audio muted.":"Audio enabled.");return;}
  if(overlay_==Overlay::Map){if(k>=SDLK_1&&k<=SDLK_9&&std::size_t(k-SDLK_1)<pack_.regions.size())travel(unsigned(k-SDLK_1));return;}
  if(overlay_==Overlay::Dialogue){
   auto choices=councilChoices();
   if(k>=SDLK_1&&k<=SDLK_5&&std::size_t(k-SDLK_1)<choices.size())choose(choices[std::size_t(k-SDLK_1)]);
   return;
  }
  if(overlay_==Overlay::Resonator){if(k>=SDLK_4&&k<=SDLK_6)tune(int(k-SDLK_4));if(k==SDLK_7)note(session_.tech().brew(session_.bag,session_.character)?"Restored vitality.":"Alchemy unavailable.");if(k==SDLK_8)note(session_.tech().enchant(session_.bag)?"Item attuned.":"Attunement unavailable.");return;}
  if(overlay_==Overlay::Inventory){
   unsigned n=unsigned(session_.bag.counts.size());if(k==SDLK_UP)selected_=(selected_+n-1)%n;else if(k==SDLK_DOWN)selected_=(selected_+1)%n;
   else if(k==SDLK_E)item('e');else if(k==SDLK_G)item('g');else if(k==SDLK_P)item('p');else if(k==SDLK_T)item('t');else if(k==SDLK_R)item('r');else if(k==SDLK_B)item('b');else if(k==SDLK_V)item('v');return;
  }
  if(overlay_!=Overlay::None)return;
  if(k==SDLK_H||k==SDLK_F||k==SDLK_E)interact();else if(k==SDLK_SPACE)encounter();
  else if(k>=SDLK_1&&k<=SDLK_3)spell(int(k-SDLK_1));
  else if(k>=SDLK_4&&k<=SDLK_6)tune(int(k-SDLK_4));
 }
 bool click(Vec2 p){for(auto i=actions_.rbegin();i!=actions_.rend();++i)if(i->rect.contains(p)){auto fn=i->invoke;actions_.clear();fn();return true;}return false;}
 void events(){
  SDL_Event e;while(SDL_PollEvent(&e)){
   if(e.type==SDL_EVENT_QUIT){running_=false;continue;}
   if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat)key(e.key.key);
   if(e.type==SDL_EVENT_TEXT_INPUT&&screen_==Screen::Creation&&editing_&&draft_.name.size()+SDL_strlen(e.text.text)<=48)draft_.name+=e.text.text;
   if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){switch(e.gbutton.button){case SDL_GAMEPAD_BUTTON_SOUTH:key(screen_==Screen::Play&&overlay_==Overlay::None?SDLK_E:SDLK_RETURN);break;case SDL_GAMEPAD_BUTTON_EAST:key(SDLK_ESCAPE);break;case SDL_GAMEPAD_BUTTON_WEST:key(SDLK_SPACE);break;case SDL_GAMEPAD_BUTTON_NORTH:key(SDLK_I);break;case SDL_GAMEPAD_BUTTON_DPAD_UP:key(SDLK_UP);break;case SDL_GAMEPAD_BUTTON_DPAD_DOWN:key(SDLK_DOWN);break;case SDL_GAMEPAD_BUTTON_DPAD_LEFT:key(SDLK_LEFT);break;case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:key(SDLK_RIGHT);break;case SDL_GAMEPAD_BUTTON_START:key(SDLK_ESCAPE);break;default:break;}}
   if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&e.button.which!=SDL_TOUCH_MOUSEID){SDL_ConvertEventToRenderCoordinates(canvas_.renderer(),&e);click({e.button.x,e.button.y});continue;}
   if(e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION||e.type==SDL_EVENT_FINGER_UP){
    SDL_ConvertEventToRenderCoordinates(canvas_.renderer(),&e);touchMode_=true;
    if(e.type==SDL_EVENT_FINGER_DOWN&&click({e.tfinger.x,e.tfinger.y}))continue;
    input_.event(e,screen_==Screen::Play&&overlay_==Overlay::None&&e.tfinger.x<W*.55f&&e.tfinger.y>70);continue;
   }
   input_.event(e,false);
  }
 }
 void worldView(bool menu=false){
  auto& region=session_.world.active();auto& map=region.map;
  auto focus=menu?Vec2{260,190}:session_.player;camera_.follow(focus,{map.width()*32.f,map.height()*32.f});
  int theme=pack_.regions[session_.world.activeIndex()].theme=="volcanic"?2:pack_.regions[session_.world.activeIndex()].theme=="ash"?1:0;
  canvas_.setLook(regionLook(pack_.regions[session_.world.activeIndex()].id));
  canvas_.tiles(map,terrain_,camera_,theme);scene_.clear();
  for(const auto& c:region.population.citizens){
   int dir=2;
   if(!c.route.empty()){
    const auto next=c.route.front();int dx=next.x-c.position.x,dy=next.y-c.position.y;
    dir=std::abs(dx)>std::abs(dy)?(dx>0?1:3):(dy>0?2:0);
   }
   scene_.create({c.position.x*32.f+16,c.position.y*32.f+16},{std::size_t(c.faction=="Dwemer Guild"?1:2),
      dir,c.route.empty()?0:1+int((clock_.tick()/10+unsigned(c.id))%2)});
  }
  scene_.create(session_.councilPosition(),{3,2,0});
  auto& a=region.actor;if(a.active()||!a.rewarded)scene_.create({a.position.x*32.f+16,a.position.y*32.f+16},{4,2,a.active()?1+int(clock_.tick()/16%2):0});
  auto device=session_.resonatorPosition();
  if(session_.tech().automaton)scene_.create({device.x+20,device.y},{4,2,0});
  auto p=camera_.screen(device);canvas_.atlasImage(terrain_,AtlasKind::Terrain,4,theme,{p.x-16,p.y-16,32,32});
  if(!menu)scene_.create(session_.player,{0,session_.facing,session_.moving?1+int(clock_.tick()/8%2):0});
  canvas_.drawScene(scene_,sprites_,camera_);canvas_.lighting(map,camera_,focus,region.population.minute,theme,clock_.tick());
 }
 void renderMenu(){
  worldView(true);canvas_.fill({0,0,W,H},{8,14,18,140});canvas_.panel({56,44,688,362},{18,27,31,245});
  label(83,68,"TES CHRONICLES",gold,1.25f);heading(83,107,"THE LOST DWEMER");
  label(83,147,"A journey into the Resonant Halls",muted);
  canvas_.outline({82,182,636,1},{106,94,68});
  button({83,203,278,36},tr("new","New journey [N]"),[this]{newGame();},menuOption_==0);
  button({83,248,278,36},tr("continue","Continue [L]"),[this]{load();},menuOption_==1);
  button({83,293,278,36},tr("exit","Exit [Esc]"),[this]{running_=false;},menuOption_==2);
  canvas_.panel({454,196,218,139},{26,36,39,255});canvas_.atlasImage(sprites_[0],AtlasKind::Actor,0,2,{516,201,96,96});
  label(476,303,"THE FIRST ERA",gold);
  label(83,358,cut(notice_,78));label(604,376,"v0.14.0",muted);button({454,345,218,25},russianUI_?"F3 English":"F3 Русский",[this]{russianUI_=!russianUI_;});
 }
 void renderCreation(){
  worldView(true);canvas_.fill({0,0,W,H},{8,14,18,160});canvas_.panel({52,32,696,386});heading(76,48,tr("create","Create your traveler"));
  std::array<std::string,5> labels={"Name: "+draft_.name,"Race: "+std::string(races[draft_.race]),"Gender: "+std::string(genders[draft_.gender]),"Class: "+std::string(classes[draft_.profession]),"Origin: "+std::string(origins[draft_.origin])};
  for(unsigned i=0;i<labels.size();++i){button({76,91+i*43.f,412,35},cut(labels[i],48),[this,i]{if(editing_)stopEdit();field_=i;if(i==0){editing_=true;SDL_StartTextInput(window_);}else cycle(1);},field_==i);
   if(i>0)button({497,91+i*43.f,32,35},"-",[this,i]{field_=i;cycle(-1);});}
  canvas_.panel({550,91,170,207},{29,40,44});canvas_.atlasImage(sprites_[draft_.race==1?2:0],AtlasKind::Actor,0,2,{585,111,100,100});
  Character preview=draft_;preview.initialize();label(564,219,"Strength "+std::to_string(preview.strength));label(564,241,"Magicka "+std::to_string(int(preview.magicka)));label(564,263,"Health "+std::to_string(int(preview.health)));
  button({76,320,412,35},tr("begin","Begin journey"),[this]{if(editing_)stopEdit();begin();},field_==5);
  button({550,320,170,35},tr("back","Back"),[this]{if(editing_)stopEdit();screen_=Screen::Menu;});
  label(76,370,editing_?"Enter name, Return to finish": "Arrow keys / click to select and change",muted);label(76,390,cut(notice_,78));
 }
 void miniMap(){
  const auto& m=session_.world.active().map;float scale=std::min(108.f/m.width(),68.f/m.height());float left=676,top=48;
  canvas_.fill({left-5,top-5,m.width()*scale+10,m.height()*scale+10},{15,24,28,220});
  if(auto* thumbnail=minimaps_[session_.world.activeIndex()])canvas_.image(thumbnail,{left,top,m.width()*scale,m.height()*scale});
  else for(int y=0;y<m.height();++y)for(int x=0;x<m.width();++x){char t=m.at(x,y);canvas_.fill({left+x*scale,top+y*scale,scale,scale},t=='#'||t=='m'?Color{110,103,84}:Color{45,56,59});}
  canvas_.fill({left+session_.player.x/32*scale-1,top+session_.player.y/32*scale-1,3,3},gold);
 }
 void hud(){
  auto& c=session_.character;auto& r=session_.world.active();
  canvas_.fill({0,0,W,37},{13,23,28,242});canvas_.fill({0,36,W,1},{163,123,74});
  label(14,9,pack_.regions[session_.world.activeIndex()].name,gold);label(353,9,"DAY "+std::to_string(session_.world.time()/1440+1)+"  "+timeText(r.population.minute));
  label(613,9,"REP "+std::to_string(r.population.reputation),muted);
  canvas_.fill({0,390,W,60},{13,23,28,246});canvas_.fill({0,389,W,1},{163,123,74});
  label(12,395,"HP",cream);widgets_.bar({40,400,115,9},c.health,c.endurance*2.f,{179,63,52});
  label(12,410,"MP",cream);widgets_.bar({40,415,115,9},c.magicka,c.intelligence*2.f,{70,134,206});
  label(12,425,"SP",cream);widgets_.bar({40,430,115,9},c.stamina,c.endurance*2.f,{83,178,118});
  button({170,410,84,29},"I Bag",[this]{open(Overlay::Inventory);});
  button({260,410,100,29},"J Journal",[this]{open(Overlay::Journal);});
  button({366,410,85,29},"M Map",[this]{open(Overlay::Map);});
  button({457,410,104,29},"E Talk",[this]{interact();});
  button({567,410,87,29},"Save",[this]{save();});
  button({660,410,126,29},"F1 Controls",[this]{open(Overlay::Help);});
  label(170,392,cut(notice_,74),muted);
  if(overlay_==Overlay::None){miniMap();
   if(nearArtisan())label(12,40,"E - Speak / Trade",gold);else if(nearTech())label(12,40,"E - Resonator",gold);
   if(session_.character.health<=0){canvas_.panel({212,145,376,118});heading(234,162,"Journey ended");button({234,211,154,28},"Load save",[this]{load();});button({400,211,165,28},"Main menu",[this]{screen_=Screen::Menu;});}
   if(touchMode_&&session_.character.health>0){button({662,330,124,29},"Encounter",[this]{encounter();});button({662,294,124,29},"Heal",[this]{spell(0);});if(input_.usingTouch()){auto o=input_.touchOrigin();canvas_.outline({o.x-30,o.y-30,60,60},{222,184,102,150});}}
  }
 }
 void inventory(){
  panel(tr("inventory","Inventory"));
  auto& b=session_.bag;auto& r=session_.world.active();bool nearby=nearArtisan();
  label(77,88,"Weight "+std::to_string(b.weight())+" / "+std::to_string(b.capacity),muted);
  label(80,115,"ITEM                       BAG   CHEST   SHOP   GROUND",gold);
  unsigned start=selected_>4?selected_-4:0;
  for(unsigned i=start;i<b.counts.size()&&i<start+5;++i){
   float y=139+(i-start)*29;Bounds row{76,y,648,26};if(i==selected_)canvas_.fill(row,{76,70,53});canvas_.outline(row,{66,76,73});actions_.push_back({row,[this,i]{selected_=i;}});
   label(84,y+5,cut((*b.definitions)[i].name,23));label(290,y+5,std::to_string(b.count(int(i))));
   label(345,y+5,std::to_string(r.chest.count(int(i))));label(414,y+5,std::to_string(r.merchant.count(int(i))));label(482,y+5,std::to_string(r.ground.count(int(i))));
   if(b.equipped[0]==int(i)||b.equipped[1]==int(i))label(563,y+5,"Equipped",gold);
  }
  button({76,287,100,27},"Equip [E]",[this]{item('e');});button({181,287,88,27},"Drop [G]",[this]{item('g');});button({274,287,100,27},"Pick [P]",[this]{item('p');});
  button({379,287,70,27},"Prev",[this]{selected_=(selected_+unsigned(session_.bag.counts.size())-1)%unsigned(session_.bag.counts.size());});
  button({454,287,70,27},"Next",[this]{selected_=(selected_+1)%unsigned(session_.bag.counts.size());});
  button({76,320,100,27},"Take [T]",[this]{item('t');},false,nearby);button({181,320,105,27},"Store [R]",[this]{item('r');},false,nearby);button({291,320,100,27},"Buy [B]",[this]{item('b');},false,nearby);button({396,320,100,27},"Sell [V]",[this]{item('v');},false,nearby);
  label(76,358,nearby?"Artisan's stock available.":"Approach the artisan to trade or use storage.",muted);
 }
 void dialogue(){
  panel(tr("dialogue","Artisan's council"));
  const auto& id=pack_.regions[session_.world.activeIndex()].id;
  std::string lead="The brass frame carries a voice from beyond the mountain.";
  std::string hint="Bring two gears for the workshop, or consult your journal.";
  if(id=="siphon"){lead="Water is rising through the old pressure pipes.";hint="Tune the eastern pump, then return to the entrance keeper.";}
  if(id=="archive"){lead="Two seals lie on the reading table. Who may open the record?";hint="Each delegation must trust you before both will sign.";}
  if(id=="city"){lead="The Guild needs a crystal from the Ember Siphon.";hint="Check the siphon keeper's supply chest.";}
  if(id=="settlement"){lead="A cracked well is threatening the settlement's water.";hint="Find a copper ingot at the Siphon and ash salt at the Archive.";}
  label(76,98,lead);label(76,118,hint,muted);
  auto choices=councilChoices();
  if(choices.empty())label(76,156,"No council business here right now.",muted);
  // Shipped content exposes at most four simultaneous choices. Button and key share the same index map.
  for(std::size_t row=0;row<choices.size()&&row<5;++row){
   auto i=choices[row];const auto& o=session_.dialogue.options()[i];
   button({76,150+row*31.f,648,27},std::to_string(row+1)+". "+o.label,[this,i]{choose(i);});
  }
  button({76,315,201,30},"Open trade / chest",[this]{open(Overlay::Inventory);});
  label(76,356,"Council decisions are final. Use your journal for directions.",muted);
 }
 void journal(){
  panel(tr("journal","Journal"));const auto& v=session_.story;const int stage=v.at("stage");
  const char* objective[]={"Speak to a council artisan and choose a path.",
   "Tune the Resonant Halls device and report there.",
   "Ember Siphon: tune the eastern pump, then report at the entrance.",
   "Archive of Two Voices: take the echo to the central reading court.",
   "The final record has been sealed."};
  label(76,99,"THE RESONANT HALLS",gold);label(76,121,objective[stage]);
  const char* fate[]={"Seek two factions' trust for a joint charter.","The Guild keeps the tonal record.",
   "The Delegation safeguards the record.","Both factions signed the open charter."};
  label(76,143,fate[v.at("ending")],muted);
  label(76,178,"REGIONAL REQUESTS",gold);
  label(76,200,v.at("side")?"Workshop: gears delivered.":"Workshop: bring two gears to any council artisan.");
  label(76,223,v.at("survey")?"Guild survey: crystal delivered.":"City of Brass: bring one crystal from the Ember Siphon chest.");
  label(76,246,v.at("well")?"Ashland well: water restored.":"Ashland well: bring copper (Siphon chest) and salt (Archive chest).");
  label(76,282,"STANDING",gold);
  label(76,306,"Guild: "+std::to_string(session_.guildFavor())+"    Delegation: "+std::to_string(session_.envoyFavor())+
   "    Path: "+(v.at("allegiance")==1?"Research":v.at("allegiance")==-1?"Diplomacy":"Undecided"));
  label(76,338,"Athletics "+std::to_string(session_.character.skill[0])+" / Alchemy "+std::to_string(session_.character.skill[1])+" / Mysticism "+std::to_string(session_.character.skill[2]),muted);
 }
 void map(){
  panel(tr("map","World travel"));
  for(unsigned i=0;i<pack_.regions.size()&&i<7;++i)button({76,100+i*42.f,648,34},std::to_string(i+1)+"  "+pack_.regions[i].name+(i==session_.world.activeIndex()?"  [Current]":""),[this,i]{travel(i);},i==session_.world.activeIndex());
  label(76,358,"Time continues in every region. Objects remain where you left them.",muted);
 }
 void resonator(){
  panel(tr("resonator","Tonal resonator"));label(76,98,"Align the three frequencies to 1 / 3 / 2.",muted);
  for(unsigned i=0;i<3;++i){auto x=100+i*204.f;canvas_.panel({x,139,174,113});label(x+18,155,"Frequency "+std::to_string(i+1),gold);heading(x+18,181,std::to_string(session_.tech().tones[i]));button({x+18,214,138,26},"Tune ["+std::to_string(4+i)+"]",[this,i]{tune(int(i));},false,!session_.tech().unlocked);}
  label(76,270,session_.tech().unlocked?"Network synchronized.":"Waiting for alignment.",gold);
  button({76,305,254,32},"7 Alchemy",[this]{note(session_.tech().brew(session_.bag,session_.character)?"Restored vitality.":"Alchemy unavailable.");});
  button({342,305,254,32},"8 Attune equipment",[this]{note(session_.tech().enchant(session_.bag)?"Item attuned.":"Attunement unavailable.");});
 }
 void help(){
  panel(tr("controls","Controls"));
  const char* lines[]={"WASD / left stick / drag on left: move","E or F: interact with nearby citizen or machine","Space: encounter / recover automaton components","1-3: restoration, insight and protective ward","I: inventory   J: journal   M: travel map","F5: save   F9: load   F2: audio   F3: UI language","Esc: close panel / return to main menu"};
  for(int i=0;i<7;++i)label(76,100+i*31.f,lines[i]);
  button({76,330,180,30},"Main menu",[this]{screen_=Screen::Menu;overlay_=Overlay::None;});
  button({457,330,247,30},canvas_.lowEffects()?"F4: Reduced effects":"F4: Full atmosphere",
   [this]{canvas_.setLowEffects(!canvas_.lowEffects());});
  button({270,330,180,30},sound_.muted()?"Enable audio":"Mute audio",[this]{sound_.toggle();});
 }
 void render(){
  actions_.clear();canvas_.color({13,19,23});SDL_RenderClear(canvas_.renderer());
  if(screen_==Screen::Menu)renderMenu();else if(screen_==Screen::Creation)renderCreation();else{
   worldView();hud();
   if(overlay_!=Overlay::None){actions_.clear();canvas_.fill({0,37,W,352},{4,9,13,134});
    switch(overlay_){case Overlay::Inventory:inventory();break;case Overlay::Dialogue:dialogue();break;case Overlay::Journal:journal();break;case Overlay::Map:map();break;case Overlay::Resonator:resonator();break;case Overlay::Help:help();break;default:break;}
   }
  }
  SDL_RenderPresent(canvas_.renderer());
 }
 // Deterministic view of a live gameplay scene (same tiles, entities, lighting and HUD as play).
 bool captureRegion(std::string_view id,int minute){
  auto it=std::find_if(pack_.regions.begin(),pack_.regions.end(),[&](const auto& region){return region.id==id;});
  if(it==pack_.regions.end()||minute<0||minute>=1440||!session_.travel(std::size_t(it-pack_.regions.begin())))return false;
  session_.world.advance(unsigned((minute-session_.world.active().population.minute+1440)%1440));
  auto& r=session_.world.active();
  auto station=id=="archive"?session_.councilPosition():session_.resonatorPosition();
  for(auto offset:{Vec2{-32,32},Vec2{32,32},Vec2{-32,0},Vec2{0,0}}){
   Vec2 pos{station.x+offset.x,station.y+offset.y};
   if(!r.map.blocked(pos.x,pos.y)){session_.player=pos;break;}
  }
  screen_=Screen::Play;overlay_=Overlay::None;render();return true;
 }
 void loop(bool smoke=false){
  Uint64 previous=SDL_GetTicksNS();unsigned frames=0;render();
  while(running_){events();if(!running_)break;auto now=SDL_GetTicksNS();double elapsed=double(now-previous)/1e9;previous=now;
   clock_.advance(elapsed,[&](std::uint64_t){if(screen_==Screen::Play){session_.step(input_.motion(),overlay_==Overlay::None);if(session_.character.health<=0){overlay_=Overlay::None;input_.clear();}if((overlay_==Overlay::Dialogue||overlay_==Overlay::Resonator)&&!(overlay_==Overlay::Dialogue?nearArtisan():nearTech()))overlay_=Overlay::None;}});
   sound_.update();render();if(smoke&&++frames>=8)break;SDL_Delay(8);
  }
 }
};
}
int main(int argc,char** argv){
 const std::string base=SDL_GetBasePath()?SDL_GetBasePath():"";
 if(argc>1&&std::string_view(argv[1])=="--capture"){
  // Offscreen software capture is independent of window system, device GPU and existing saves.
  if(argc!=4&&argc!=5){SDL_Log("Usage: lost_dwemer --capture REGION output.bmp [minute 0..1439]");return 2;}
  int minute=480;
  if(argc==5){std::string_view value=argv[4];auto [end,ec]=std::from_chars(value.data(),value.data()+value.size(),minute);
   if(ec!=std::errc{}||end!=value.data()+value.size()||minute<0||minute>=1440)return 2;}
  SDL_Surface* surface=SDL_CreateSurface(1280,720,SDL_PIXELFORMAT_RGBA32);if(!surface)return 2;
  SDL_Renderer* renderer=SDL_CreateSoftwareRenderer(surface);int result=2;
  if(renderer){
   SDL_SetRenderLogicalPresentation(renderer,int(W),int(H),SDL_LOGICAL_PRESENTATION_LETTERBOX);
   {Game game(nullptr,renderer);std::string error;
    if(game.init(base,error,false)&&game.captureRegion(argv[2],minute)&&SDL_SaveBMP(surface,argv[3]))result=0;
    else SDL_Log("Capture failed: %s (%s)",error.c_str(),SDL_GetError());}
   SDL_DestroyRenderer(renderer);
  }
  SDL_DestroySurface(surface);return result;
 }
 if(argc>1&&std::string_view(argv[1])=="--validate"){
  Pack pack;Session s;std::string e;bool ok=pack.load(std::filesystem::path(base)/"assets",e)&&s.initialize(pack,Character{},e);if(!ok)SDL_Log("%s",e.c_str());return ok?0:1;
 }
 SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
 if(!SDL_Init(SDL_INIT_VIDEO)){SDL_Log("%s",SDL_GetError());return 1;}SDL_InitSubSystem(SDL_INIT_AUDIO|SDL_INIT_GAMEPAD);
 SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;
 if(!SDL_CreateWindowAndRenderer("TES Chronicles - The Lost Dwemer",1280,720,SDL_WINDOW_RESIZABLE,&window,&renderer)){SDL_Log("%s",SDL_GetError());SDL_Quit();return 1;}
 SDL_SetRenderLogicalPresentation(renderer,int(W),int(H),SDL_LOGICAL_PRESENTATION_LETTERBOX);SDL_SetRenderVSync(renderer,1);
 int result=0;
 {Game game(window,renderer);std::string error;if(!game.init(base,error)){SDL_Log("%s",error.c_str());SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Chronicles",error.c_str(),window);result=2;}else game.loop(argc>1&&std::string_view(argv[1])=="--smoke");}
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
