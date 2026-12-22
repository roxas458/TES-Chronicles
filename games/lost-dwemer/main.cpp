#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "PartyNet.hpp"
#include "content/Locale.hpp"
#include <fstream>
#include "graphics/Presentation.hpp"
#include "ui/Widgets.hpp"
#include "interface/Resonance.hpp"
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
using lost_dwemer::PartyAction;
namespace {
constexpr float W=800,H=450;
constexpr Color gold{218,178,105},cream{236,222,193},muted{164,173,170};
enum class Screen{Menu,Creation,Play};
enum class Overlay{None,Inventory,Dialogue,Journal,Map,Resonator,Help,Pause};
enum class Front{Home,Join,Settings};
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
 lost_dwemer::PartyNet party_;
 std::array<lost_dwemer::PartyAvatar,4> shownParty_{};
 std::filesystem::path partyFile_;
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
 resonance::Plate ui_;
 Front front_=Front::Home;
 int focus_=0; bool focusRing_=false,fromPause_=false,captureUI_=false;
 std::string endpoint_="127.0.0.1:25715";
 public:
 Game(SDL_Window* w,SDL_Renderer* r):window_(w),canvas_(r),widgets_(canvas_){}
 ~Game(){leaveCoop();for(auto* thumbnail:minimaps_)if(thumbnail)SDL_DestroyTexture(thumbnail);}
 bool init(const std::string& base,std::string& error,bool useSaveSlot=true){
  if(!pack_.load(std::filesystem::path(base)/"assets",error)||!session_.initialize(pack_,draft_,error))return false;
  {std::ifstream en(pack_.root/"ui_en.txt"),ru(pack_.root/"ui_ru.txt");if(!english_.load(en)||!russian_.load(ru)){error="Invalid UI locale";return false;}}
  if(!canvas_.init(base+"assets/")){error="Missing shared UI assets";return false;}
  if(!ui_.init(canvas_,base+"assets/")){error="Missing interface artwork or typography";return false;}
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
  char* pref=useSaveSlot?SDL_GetPrefPath("Chronicles","LostDwemer"):nullptr;
  if(pref){saveFile_=std::filesystem::path(pref)/"chronicles-0.12.sav";partyFile_=std::filesystem::path(pref)/"chronicles-party-0.15.sav";SDL_free(pref);uiPrefs(false);}
  return true;
 }
 bool netActive()const{return party_.active();}
 bool netHost()const{return party_.isHost();}
 std::string netStatus()const{return party_.status();}
 void hostCoop(){startHost(25715);}
 bool startHost(uint16_t port){
  if(netActive()){note("Leave your current party first.");return false;}
  Session next;std::string err;
  if(!next.initialize(pack_,Character{},err)){note(err);return false;}
  std::error_code ec;bool exists=!partyFile_.empty()&&std::filesystem::exists(partyFile_,ec);
  if(ec||(exists&&!next.load(partyFile_,err))){note("Cannot restore party save: "+err);return false;}
  if(!party_.host(next,port,err)){note(err);return false;}
  session_=std::move(next);screen_=Screen::Play;overlay_=Overlay::None;selected_=0;input_.clear();
  note(exists?"Party campaign restored.":"Party created. Share your LAN/VPN IPv4 address.");return true;
 }
 bool startJoin(std::string endpoint){
  if(netActive()){note("Leave your current party first.");return false;}
  auto colon=endpoint.find(':');uint16_t port=25715;
  if(colon!=std::string::npos){
   std::string_view number=std::string_view(endpoint).substr(colon+1);
   auto [end,ec]=std::from_chars(number.data(),number.data()+number.size(),port);
   if(ec!=std::errc{}||end!=number.data()+number.size()||!port){note("Invalid port (1-65535).");return false;}
   endpoint.resize(colon);
  }
  std::string err;Session next;if(!next.initialize(pack_,Character{},err)||!party_.join(next,endpoint,port,err)){note(err);return false;}
  session_=std::move(next);overlay_=Overlay::None;input_.clear();note("Connecting...");return true;
 }
 void joinCoop(std::string endpoint){startJoin(std::move(endpoint));}
 void leaveCoop(){
  if(!netActive())return;
  std::string err;if(netHost()&&session_.character.health>0&&!partyFile_.empty()&&!session_.save(partyFile_,err)){note(err);SDL_Log("Could not save party: %s",err.c_str());}
  party_.close();shownParty_={};input_.clear();
 }
 bool partyAction(PartyAction a,int arg=0,int extra=0){
  if(!netActive())return false;
  auto result=party_.command(session_,a,arg,extra);if(!result.empty())note(result);return true;
 }
 void brew(){if(!partyAction(PartyAction::Brew))note(session_.tech().brew(session_.bag,session_.character)?"Restored vitality.":"Alchemy unavailable.");}
 void enchant(){if(!partyAction(PartyAction::Enchant))note(session_.tech().enchant(session_.bag)?"Item attuned.":"Attunement unavailable.");}
 std::string tr(const std::string& id,const std::string& fallback)const{return (russianUI_?russian_:english_).get(id,fallback);}
 void note(std::string s){notice_=std::move(s);}
 #include "interface/FrontEnd.inc"
 #include "interface/FieldBook.inc"
 #include "interface/Navigation.inc"
 void newGame(){leaveCoop();draft_=Character{};screen_=Screen::Creation;field_=0;editing_=false;notice_.clear();}
 void begin(){
  if(draft_.name.empty()){note("Enter a character name.");return;}
  std::string e;if(!session_.initialize(pack_,draft_,e)){note(e);return;}screen_=Screen::Play;overlay_=Overlay::None;selected_=0;note("Explore the halls. Visit the artisan to begin.");input_.clear();sound_.cue(5);
 }
 void load(){
  if(netActive()){note("Leave the party before loading a solo save.");return;}
  std::string e;Session next;if(!next.initialize(pack_,Character{},e)||!next.load(saveFile_,e)){note(e);return;}session_=std::move(next);screen_=Screen::Play;overlay_=Overlay::None;selected_=0;note("Journey restored.");input_.clear();sound_.cue(7);
 }
 void save(){if(netHost()&&session_.character.health<=0){note("Last living party checkpoint kept.");return;}if(netActive()&&!netHost()){note("Only the host can save the party.");return;}std::string e;if(session_.save(netHost()?partyFile_:saveFile_,e)){note("Progress saved.");sound_.cue(7);}else note(e);}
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
  if(partyAction(PartyAction::Greet))return;
  auto& pop=session_.world.active().population;
  int id=0;float best=48;for(auto& c:pop.citizens){float d=std::hypot(session_.player.x-(c.position.x*32+16),session_.player.y-(c.position.y*32+16));if(d<best){best=d;id=c.id;}}
  if(id&&pop.greet(id)){auto& c=pop.citizens[std::size_t(id-1)];const bool guild=c.faction=="Dwemer Guild";int favor=guild?session_.guildFavor():session_.envoyFavor();
   note(c.name+": "+(favor>=2?(guild?"The Guild remembers your help.":"You have friends among the envoys."):"Welcome, traveler."));sound_.cue(2);}
  else note("No one nearby. Find the artisan or a citizen.");
 }
 void encounter(){
  if(partyAction(PartyAction::Encounter))return;
  if(session_.character.health<=0||session_.attackCooldown)return;auto& a=session_.world.active().actor;
  if(!session_.near(a.position.x*32.f+16,a.position.y*32.f+16)){note("No automaton within reach.");return;}
  if(a.encounter(session_.character,session_.bag)){session_.attackCooldown=30;note("Automaton integrity: "+std::to_string(a.vitality));sound_.cue(0);}
  else if(a.reward(session_.bag)){note("Recovered two brass gears.");sound_.cue(8);}
 }
 void spell(int i){if(partyAction(PartyAction::Spell,i))return;if(session_.character.health<=0)return;note(session_.magic.cast(session_.character,Spell(i))?"Spell activated.":"Not enough magicka.");sound_.cue(4+i);}
 void tune(int i){if(partyAction(PartyAction::Tune,i))return;if(!nearTech()||session_.character.health<=0)return;session_.tech().tune(unsigned(i));note(session_.tech().unlocked?"Resonance achieved.":"Tonal frequency adjusted.");sound_.cue(2+i*3);}
 std::vector<std::size_t> councilChoices()const{
  std::vector<std::size_t> result;
  auto state=session_.conditions();const auto& options=session_.dialogue.options();
  for(std::size_t i=0;i<options.size();++i)
   if(session_.dialogue.available(options[i].id,state))result.push_back(i);
  return result;
 }
 void choose(std::size_t option){if(partyAction(PartyAction::Choose,int(option)))return;if(!nearArtisan())return;if(session_.choose(option)){note("Journal updated.");sound_.cue(7);}else note("Could not accept the reward. Check your bag.");}
 void travel(unsigned id){if(partyAction(PartyAction::Travel,int(id))){if(netHost()){overlay_=Overlay::None;input_.clear();}return;}if(session_.travel(id)){overlay_=Overlay::None;input_.clear();note("Arrived at "+pack_.regions[id].name);sound_.cue(5);}}
 void item(char action){
  if(partyAction(PartyAction::Item,int(action),int(selected_)))return;
  if(session_.character.health<=0)return;
  auto& r=session_.world.active();auto& b=session_.bag;int i=int(selected_);bool near=nearArtisan(),ok=false;
  switch(action){case 'e':ok=b.equip(i);break;case 'g':ok=transfer(b,r.ground,i,1);break;case 'p':ok=transfer(r.ground,b,i,1);break;
   case 't':ok=near&&transfer(r.chest,b,i,1);break;case 'r':ok=near&&transfer(b,r.chest,i,1);break;case 'b':ok=near&&purchase(b,r.merchant,i,1);break;case 'v':ok=near&&purchase(r.merchant,b,i,1);break;}
  note(ok?"Inventory updated.":"Unavailable, insufficient items or capacity.");if(ok)sound_.cue(3);
 }
 void key(SDL_Keycode k){
  if(interfaceKey(k))return;
  if(screen_==Screen::Creation){
   if(editing_){if(k==SDLK_ESCAPE||k==SDLK_RETURN)stopEdit();else if(k==SDLK_BACKSPACE&&!draft_.name.empty()){do{auto byte=static_cast<unsigned char>(draft_.name.back());draft_.name.pop_back();if((byte&0xc0)!=0x80)break;}while(!draft_.name.empty());}return;}
   if(k==SDLK_ESCAPE){screen_=Screen::Menu;return;}if(k==SDLK_UP)field_=(field_+5)%6;else if(k==SDLK_DOWN)field_=(field_+1)%6;else if(k==SDLK_LEFT||k==SDLK_RIGHT)cycle(k==SDLK_LEFT?-1:1);else if(k==SDLK_RETURN)confirmField();return;
  }
  if(k==SDLK_F5){save();return;}if(k==SDLK_F9){load();return;}
  if(k==SDLK_I){open(Overlay::Inventory);return;}if(k==SDLK_J){open(Overlay::Journal);return;}if(k==SDLK_M){open(Overlay::Map);return;}if(k==SDLK_F1){open(Overlay::Help);return;}if(k==SDLK_F2){sound_.toggle();note(sound_.muted()?"Audio muted.":"Audio enabled.");return;}
  if(overlay_==Overlay::Map){if(k>=SDLK_1&&k<=SDLK_9&&std::size_t(k-SDLK_1)<pack_.regions.size())travel(unsigned(k-SDLK_1));return;}
  if(overlay_==Overlay::Dialogue){
   auto choices=councilChoices();
   if(k>=SDLK_1&&k<=SDLK_5&&std::size_t(k-SDLK_1)<choices.size())choose(choices[std::size_t(k-SDLK_1)]);
   return;
  }
  if(overlay_==Overlay::Resonator){if(k>=SDLK_4&&k<=SDLK_6)tune(int(k-SDLK_4));if(k==SDLK_7)brew();if(k==SDLK_8)enchant();return;}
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
   if(e.type==SDL_EVENT_MOUSE_MOTION){SDL_ConvertEventToRenderCoordinates(canvas_.renderer(),&e);setMouse({e.motion.x,e.motion.y});}
   if(e.type==SDL_EVENT_TEXT_INPUT&&front_==Front::Join&&editing_){appendAddress(e.text.text);continue;}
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
  auto focus=menu?Vec2{260,190}:(!netHost()&&party_.ready()&&shownParty_[party_.slot()].present?shownParty_[party_.slot()].pos:session_.player);camera_.follow(focus,{map.width()*32.f,map.height()*32.f});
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
  if(!menu){
   if(party_.ready()){
    for(const auto& actor:(netHost()?party_.members():shownParty_))if(actor.present)
     scene_.create(actor.pos,{0,actor.facing,actor.moving?1+int(clock_.tick()/8%2):0});
   }else scene_.create(session_.player,{0,session_.facing,session_.moving?1+int(clock_.tick()/8%2):0});
  }
  canvas_.drawScene(scene_,sprites_,camera_);canvas_.lighting(map,camera_,focus,region.population.minute,theme,clock_.tick());
  if(!menu&&party_.ready()){
   constexpr Color tags[]={{245,206,113},{114,221,202},{173,175,252},{242,160,119}};int id=0;
   for(const auto& actor:(netHost()?party_.members():shownParty_)){if(actor.present){auto at=camera_.screen(actor.pos);
    float tagY=at.y-39.f;
    if(at.x>=2&&at.x<=267&&tagY<56&&at.y>=45)tagY=at.y+4; // do not hide the badge behind the location header at spawn
    canvas_.fill({at.x-10,tagY,20,12},{15,23,27,210});
    label(at.x-7,tagY,"P"+std::to_string(id+1),tags[id],.75f);}++id;}
  }
 }
 void miniMap(){
  const auto& m=session_.world.active().map;float scale=std::min(108.f/m.width(),68.f/m.height());float left=660,top=51;
  canvas_.fill({left-5,top-5,m.width()*scale+10,m.height()*scale+10},{15,24,28,220});
  if(auto* thumbnail=minimaps_[session_.world.activeIndex()])canvas_.image(thumbnail,{left,top,m.width()*scale,m.height()*scale});
  else for(int y=0;y<m.height();++y)for(int x=0;x<m.width();++x){char t=m.at(x,y);canvas_.fill({left+x*scale,top+y*scale,scale,scale},t=='#'||t=='m'?Color{110,103,84}:Color{45,56,59});}
  canvas_.fill({left+session_.player.x/32*scale-1,top+session_.player.y/32*scale-1,3,3},gold);
 }
 #include "interface/Council.inc"
 void render(){
  actions_.clear();canvas_.color({13,19,23});SDL_RenderClear(canvas_.renderer());
  if(screen_==Screen::Menu)renderMenu();else if(screen_==Screen::Creation)renderCreation();else{
   worldView();hud();
   if(overlay_!=Overlay::None){actions_.clear();
    switch(overlay_){case Overlay::Inventory:inventory();break;case Overlay::Dialogue:dialogue();break;case Overlay::Journal:journal();break;case Overlay::Map:map();break;case Overlay::Resonator:resonator();break;case Overlay::Help:help();break;case Overlay::Pause:pause();break;default:break;}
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
   clock_.advance(elapsed,[&](std::uint64_t){
    if(netActive()){
     bool wasReady=party_.ready();auto region=session_.world.activeIndex();
     party_.step(session_,screen_==Screen::Play&&overlay_==Overlay::None?input_.motion():Vec2{});
     if(party_.ready()&&!netHost()){
      // Smooth authoritative 20 Hz poses at the display/simulation cadence.
      // Never use the interpolated points for interactions, save data or collisions.
      const auto& truth=party_.members();
      for(int i=0;i<4;++i){
       auto prior=shownParty_[i];shownParty_[i]=truth[i];
       if(!wasReady||region!=session_.world.activeIndex()||!prior.present||!truth[i].present)continue;
       auto dx=truth[i].pos.x-prior.pos.x,dy=truth[i].pos.y-prior.pos.y;
       if(dx*dx+dy*dy>1024.f||dx*dx+dy*dy<.01f)continue;
       Vec2 view{prior.pos.x+.5f*dx,prior.pos.y+.5f*dy};
       if(!session_.world.active().map.blocked(view.x,view.y))shownParty_[i].pos=view;
      }
     }
     if(!wasReady&&party_.ready()){setFront(Front::Home);screen_=Screen::Play;overlay_=Overlay::None;selected_=0;input_.clear();note("Joined the party.");}
     if(!netActive()){setFront(Front::Home);fromPause_=false;screen_=Screen::Menu;overlay_=Overlay::None;input_.clear();}
     else if(region!=session_.world.activeIndex()){overlay_=Overlay::None;input_.clear();}
     auto notice=party_.takeNotice();if(!notice.empty())note(notice);
    }else if(screen_==Screen::Play&&overlay_!=Overlay::Pause)session_.step(input_.motion(),overlay_==Overlay::None);
    if(screen_==Screen::Play){
     if(session_.character.health<=0){overlay_=Overlay::None;input_.clear();}
     if((overlay_==Overlay::Dialogue||overlay_==Overlay::Resonator)&&!(overlay_==Overlay::Dialogue?nearArtisan():nearTech()))overlay_=Overlay::None;
    }
   });
   sound_.update();render();if(smoke&&++frames>=8)break;SDL_Delay(8);
  }
 }
};
}
int main(int argc,char** argv){
 const std::string base=SDL_GetBasePath()?SDL_GetBasePath():"";
 if(argc>1&&std::string_view(argv[1])=="--capture-ui"){
  if(argc!=4&&argc!=6&&argc!=7)return 2;
  int width=1280,height=720;
  if(argc>=6){auto number=[](std::string_view s,int& n){auto [p,e]=std::from_chars(s.data(),s.data()+s.size(),n);return e==std::errc{}&&p==s.data()+s.size()&&n>=320&&n<=3840;};if(!number(argv[4],width)||!number(argv[5],height))return 2;}
  bool ru=argc==7&&std::string_view(argv[6])=="ru";if(argc==7&&!ru)return 2;
  SDL_Surface* surface=SDL_CreateSurface(width,height,SDL_PIXELFORMAT_RGBA32);if(!surface)return 2;auto*r=SDL_CreateSoftwareRenderer(surface);int result=2;
  if(r){SDL_SetRenderLogicalPresentation(r,int(W),int(H),SDL_LOGICAL_PRESENTATION_LETTERBOX);
   {Game g(nullptr,r);std::string error;if(g.init(base,error,false)&&g.captureInterface(argv[2],ru)&&SDL_SaveBMP(surface,argv[3]))result=0;else SDL_Log("UI capture failed: %s",error.c_str());}SDL_DestroyRenderer(r);}
  SDL_DestroySurface(surface);return result;
 }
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
 {Game game(window,renderer);std::string error;if(!game.init(base,error)){SDL_Log("%s",error.c_str());SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Chronicles",error.c_str(),window);result=2;}else{
   if(argc>=2&&std::string_view(argv[1])=="--host"){
    uint16_t port=25715;
    if(argc==3){std::string_view text=argv[2];auto [end,ec]=std::from_chars(text.data(),text.data()+text.size(),port);if(ec!=std::errc{}||end!=text.data()+text.size()||!port)result=2;}
    else if(argc!=2)result=2;
    if(!result&&!game.startHost(port))result=2;
   }else if(argc>=2&&std::string_view(argv[1])=="--join"){if(argc!=3||!game.startJoin(argv[2]))result=2;}
   if(!result)game.loop(argc>1&&std::string_view(argv[1])=="--smoke");
  }}
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
