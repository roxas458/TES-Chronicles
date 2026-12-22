#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "world/Tilemap.hpp"
#include "world/Regions.hpp"
#include "graphics/Resources.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include "rpg/Character.hpp"
#include "rpg/Inventory.hpp"
#include "world/Npc.hpp"
#include "world/Population.hpp"
#include "world/Actor.hpp"
#include "rpg/Magic.hpp"
#include "Technology.hpp"
#include "rpg/Story.hpp"
#include <vector>
int main(int,char**) {
 if(!SDL_Init(SDL_INIT_VIDEO))return 1;
 SDL_Window* window=nullptr; SDL_Renderer* renderer=nullptr;
 if(!SDL_CreateWindowAndRenderer("TES Chronicles - The Lost Dwemer",960,540,SDL_WINDOW_RESIZABLE,&window,&renderer)){SDL_Quit();return 1;}
 SDL_SetRenderLogicalPresentation(renderer,640,360,SDL_LOGICAL_PRESENTATION_LETTERBOX);
 int result=0;
 {
 chronicles::Resources resources(renderer);
 std::string base=SDL_GetBasePath()?SDL_GetBasePath():"";
 chronicles::Tilemap map; std::ifstream file(base+"assets/complex.map");
 if(!map.load(file)){SDL_Log("Cannot load complex.map");result=2;}
 else {
 auto* floor=resources.load(base+"assets/floor.bmp");
 chronicles::Story story; std::ifstream questFile(base+"assets/quests.txt"); story.load(questFile);
 std::vector<std::string> dialogue; std::ifstream dialogueFile(base+"assets/dialogue.txt"); std::string line; while(std::getline(dialogueFile,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();dialogue.push_back(line);}
 bool journal=false, talking=false, worldMap=false; chronicles::Regions regions;
 chronicles::Actor actor; unsigned actorTicks=0; int actionCooldown=0;
 chronicles::Magic magic; lost_dwemer::Technology tech;
 chronicles::Population population; population.initialize(map); unsigned worldTicks=0;
 chronicles::Character character; character.initialize();
 chronicles::Inventory bag,chest,merchant,ground; int selected=0; bool inventoryOpen=false; std::string notice;
 auto resetItems=[&](){bag={};chest={};merchant={};ground={};bag.add(chronicles::Item::Coin,100);bag.add(chronicles::Item::Robe,1);chest.add(chronicles::Item::Gear,4);merchant.add(chronicles::Item::Armor,1);merchant.add(chronicles::Item::Tool,2);}; resetItems();
 int screen=0,field=0,facing=0; bool editing=false;
 const chronicles::Npc npc{1,"Dwemer artisan",160,80};
 char* pref=SDL_GetPrefPath("Chronicles","LostDwemer"); std::string savepath=pref?std::string(pref)+"character.sav":""; SDL_free(pref);
 float x=80,y=80,tx=0,ty=0; bool running=true,touch=false;
 SDL_FingerID finger=0;
 Uint64 previous=SDL_GetTicksNS(); double acc=0; unsigned ticks=0;
 while(running){
 SDL_Event e;
 while(SDL_PollEvent(&e)){
 if(e.type==SDL_EVENT_QUIT)running=false;
 if(e.type==SDL_EVENT_TEXT_INPUT&&screen==1&&editing&&character.name.size()+SDL_strlen(e.text.text)<=48)character.name+=e.text.text;
 if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
 auto key=e.key.key;
 if(screen==0){
 if(key==SDLK_N){screen=1;field=0;}
 if(key==SDLK_L&&!savepath.empty()){std::ifstream in(savepath);float a,b;chronicles::Character loaded;chronicles::Inventory ib,ic,im,ig;if(chronicles::load(in,loaded,a,b)&&!map.blocked(a,b)){in>>std::ws;bool ok=in.eof();if(ok){resetItems();}else if(chronicles::readInventory(in,ib)&&chronicles::readInventory(in,ic)&&chronicles::readInventory(in,im)&&chronicles::readInventory(in,ig)){bag=ib;chest=ic;merchant=im;ground=ig;ok=true;}if(ok){in>>std::ws;chronicles::Population restored;restored.initialize(map);if(in.eof()||restored.read(in,map)){in>>std::ws;lost_dwemer::Technology loadedTech;if(in.eof()||loadedTech.read(in)){in>>std::ws;chronicles::Actor loadedActor;if(in.eof()||loadedActor.read(in,map)){in>>std::ws;auto loadedStory=story;loadedStory.allegiance=0;loadedStory.stage=0;loadedStory.sideDone=false;if(in.eof()||loadedStory.read(in)){story=loadedStory;journal=talking=false;actor=loadedActor;actorTicks=0;actionCooldown=0;tech=loadedTech;magic={};population=std::move(restored);worldTicks=0;character=loaded;x=a;y=b;screen=2;inventoryOpen=false;}}}}}}}
 if(key==SDLK_ESCAPE)running=false;
 }else if(screen==1){
 if(key==SDLK_ESCAPE){SDL_StopTextInput(window);editing=false;screen=0;}
 else if(editing){if(key==SDLK_RETURN){SDL_StopTextInput(window);editing=false;}else if(key==SDLK_BACKSPACE&&!character.name.empty()){do{auto byte=static_cast<unsigned char>(character.name.back());character.name.pop_back();if((byte&0xC0)!=0x80)break;}while(!character.name.empty());}}
 else if(key==SDLK_UP)field=(field+5)%6;
 else if(key==SDLK_DOWN)field=(field+1)%6;
 else if(key==SDLK_LEFT||key==SDLK_RIGHT){int d=key==SDLK_RIGHT?1:-1;auto cycle=[d](int& v,int n){v=(v+d+n)%n;};if(field==1)cycle(character.race,int(chronicles::races.size()));if(field==2)cycle(character.gender,int(chronicles::genders.size()));if(field==3)cycle(character.profession,int(chronicles::classes.size()));if(field==4)cycle(character.origin,int(chronicles::origins.size()));}
 else if(key==SDLK_RETURN){if(field==0){editing=true;SDL_StartTextInput(window);}if(field==5&&!character.name.empty()){character.initialize();resetItems();population.initialize(map);magic={};tech={};actor={};story.allegiance=story.stage=0;story.sideDone=false;journal=talking=false;actorTicks=0;actionCooldown=0;worldTicks=0;inventoryOpen=false;x=y=80;screen=2;}}
 }else{
 if(key==SDLK_ESCAPE){if(talking||journal){talking=journal=false;}else if(inventoryOpen)inventoryOpen=false;else screen=0;}
 if(key==SDLK_M){worldMap=!worldMap;inventoryOpen=journal=talking=false;continue;}
 if(worldMap){int id=key==SDLK_1?0:key==SDLK_2?1:key==SDLK_3?2:key==SDLK_4?3:-1;if(id>=0&&regions.enter(id,base+"assets/",map,population)){x=y=80;worldMap=false;notice=chronicles::regionNames[id];}if(key==SDLK_ESCAPE)worldMap=false;continue;}
 if(key==SDLK_J){journal=!journal;talking=false;inventoryOpen=false;}
 if(key==SDLK_H&&std::hypot(x-160,y-80)<48){talking=!talking;journal=false;inventoryOpen=false;}
 if(talking){
 int choice=key==SDLK_1?1:key==SDLK_2?2:key==SDLK_3?3:key==SDLK_4?4:0;
 if(choice&&story.choose(choice,tech.unlocked,bag.counts[int(chronicles::Item::Gear)])){
 if(choice==4){bag.remove(chronicles::Item::Gear,2);bag.add(chronicles::Item::Coin,10);}
 population.reputation=std::min(100,population.reputation+2);notice="Journal updated";
 }else if(choice)notice="Requirements not met";
 continue;
 }
 if(key==SDLK_I){inventoryOpen=!inventoryOpen;journal=false;}
 if(!inventoryOpen){
 if(key==SDLK_SPACE&&actionCooldown==0&&std::hypot(x-(actor.position.x*32+16),y-(actor.position.y*32+16))<48){if(actor.encounter(character,bag)){actionCooldown=30;notice="Automaton encounter";}else if(actor.reward(bag))notice="Recovered components";}
 if(key==SDLK_1||key==SDLK_2||key==SDLK_3)notice=magic.cast(character,static_cast<chronicles::Spell>(key==SDLK_1?0:key==SDLK_2?1:2))?"Spell cast":"Insufficient magicka";
 if(std::hypot(x-240,y-80)<48){
 if(key==SDLK_4||key==SDLK_5||key==SDLK_6){tech.tune(key==SDLK_4?0:key==SDLK_5?1:2);notice=tech.unlocked?"Resonance achieved":"Resonator adjusted";}
 if(key==SDLK_7)notice=tech.brew(bag,character)?"Restored health":"Alchemy unavailable";
 if(key==SDLK_8)notice=tech.enchant(bag)?"Item attuned":"Attunement unavailable";
 }
 }
 if(key==SDLK_F&&!inventoryOpen){int id=0;float best=48;for(auto& c:population.citizens){float d=std::hypot(x-(c.position.x*32+16),y-(c.position.y*32+16));if(d<best){best=d;id=c.id;}}if(id&&population.greet(id)){for(auto& c:population.citizens)if(c.id==id)notice=c.name+" ("+c.profession+"): Greetings, traveler."; }else notice="No citizen nearby";}
 if(key==SDLK_F5&&regions.current!=0)notice="Return to complex to save";
 if(key==SDLK_F5&&regions.current==0&&!savepath.empty()){std::ofstream out(savepath);bool ok=chronicles::save(out,character,x,y);out<<'\n';ok=ok&&chronicles::writeInventory(out,bag)&&chronicles::writeInventory(out,chest)&&chronicles::writeInventory(out,merchant)&&chronicles::writeInventory(out,ground);out<<'\n';ok=ok&&population.write(out)&&tech.write(out)&&actor.write(out)&&story.write(out);notice=ok?"Saved":"Save failed";}
 if(inventoryOpen){
 using namespace chronicles;
 if(key==SDLK_UP)selected=(selected+5)%6;
 if(key==SDLK_DOWN)selected=(selected+1)%6;
 Item item=static_cast<Item>(selected);bool near=std::hypot(x-160,y-80)<48;
 if(key==SDLK_E)notice=bag.equip(item)?"Equipment changed":"Cannot equip";
 if(key==SDLK_G)notice=transfer(bag,ground,item,1)?"Dropped":"Cannot drop";
 if(key==SDLK_P)notice=transfer(ground,bag,item,1)?"Picked up":"Cannot pick up";
 if(key==SDLK_T)notice=near&&transfer(chest,bag,item,1)?"Taken":"Container unavailable or empty";
 if(key==SDLK_R)notice=near&&transfer(bag,chest,item,1)?"Stored":"Cannot store";
 if(key==SDLK_B)notice=near&&purchase(bag,merchant,item,1)?"Purchased":"Cannot purchase";
 if(key==SDLK_V)notice=near&&purchase(merchant,bag,item,1)?"Sold":"Cannot sell";
 }
 }
 }
 if(e.type==SDL_EVENT_FINGER_DOWN&&!touch){touch=true;finger=e.tfinger.fingerID;}
 if(touch&&(e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION)&&e.tfinger.fingerID==finger){tx=std::clamp((e.tfinger.x-.25f)*4,-1.f,1.f);ty=std::clamp((e.tfinger.y-.75f)*4,-1.f,1.f);}
 if(e.type==SDL_EVENT_FINGER_UP&&e.tfinger.fingerID==finger){touch=false;tx=ty=0;}
 if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){touch=false;tx=ty=0;}
 }
 const bool* k=SDL_GetKeyboardState(nullptr); 
 float dx=float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A])+tx,dy=float(k[SDL_SCANCODE_S])-float(k[SDL_SCANCODE_W])+ty;
 float len=std::hypot(dx,dy);if(len>1){dx/=len;dy/=len;}
 auto now=SDL_GetTicksNS();acc+=std::min(double(now-previous)/1e9,.25);previous=now;
 while(acc>=1./60){if(screen==2){magic.tick();if(actionCooldown>0)--actionCooldown;if(++actorTicks>=60){actorTicks=0;actor.advance(map,{int(x/32),int(y/32)});if(std::hypot(x-(actor.position.x*32+16),y-(actor.position.y*32+16))<40)actor.contact(character,magic);}if(++worldTicks>=120){population.advance(map,1);worldTicks=0;}}if(screen==2&&!worldMap&&!inventoryOpen&&!journal&&!talking&&character.health>0){float ox=x,oy=y;if(!map.blocked(x+dx*2,y))x+=dx*2;if(!map.blocked(x,y+dy*2))y+=dy*2;character.tick(1.f/60,x!=ox||y!=oy);if(len>.01f)facing=std::abs(dx)>std::abs(dy)?(dx>0?1:3):(dy>0?2:0);}acc-=1./60;++ticks;}
 float cx=std::clamp(x-320,0.f,std::max(0.f,map.width()*32.f-640)),cy=std::clamp(y-180,0.f,std::max(0.f,map.height()*32.f-360));
 SDL_SetRenderDrawColor(renderer,15,13,12,255);SDL_RenderClear(renderer);
 auto label=[&](float a,float b,const std::string& str){SDL_SetRenderDrawColor(renderer,235,215,170,255);SDL_RenderDebugText(renderer,a,b,str.c_str());};
 if(screen!=2){
 label(40,35,"THE ELDER SCROLLS: THE LOST DWEMER");
 if(screen==0){label(40,90,"N - New game");label(40,115,"L - Load game");label(40,140,"Esc - Exit");}
 else {std::string rows[]={ "Name: "+character.name,"Race: "+std::string(chronicles::races[character.race]),"Gender: "+std::string(chronicles::genders[character.gender]),"Class: "+std::string(chronicles::classes[character.profession]),"Origin: "+std::string(chronicles::origins[character.origin]),"Begin journey"};
 for(int i=0;i<6;++i)label(40,85+i*25,(field==i?"> ":"  ")+rows[i]);
 label(40,260,editing?"Type name; Enter to finish":"Arrows to select/change; Enter to confirm");
 }
 SDL_RenderPresent(renderer);SDL_Delay(8);continue;
 }
 for(int layer=0;layer<2;++layer)
 for(int j=int(cy/32);j<std::min(map.height(),int(cy/32)+13);++j)
 for(int i=int(cx/32);i<std::min(map.width(),int(cx/32)+21);++i){
 char t=map.at(i,j);SDL_FRect rect{i*32.f-cx,j*32.f-cy,31,31};
 if(layer==0){if(floor)SDL_RenderTexture(renderer,floor,nullptr,&rect);else{SDL_SetRenderDrawColor(renderer,65,52,39,255);SDL_RenderFillRect(renderer,&rect);}}
 else if(t!='.'){if(t=='#')SDL_SetRenderDrawColor(renderer,125,94,46,255);else if(t=='m')SDL_SetRenderDrawColor(renderer,155,105,35,255);else SDL_SetRenderDrawColor(renderer,190,135+int(ticks/12%2)*50,45,255);SDL_RenderFillRect(renderer,&rect);}
 }
 SDL_FRect p{x-cx-7,y-cy-7,14,14};SDL_SetRenderDrawColor(renderer,220,190,100,255);SDL_RenderFillRect(renderer,&p);
 if(len>.01f){SDL_FRect foot{x-cx-5+float(ticks/8%2)*7,y-cy+6,4,4};SDL_SetRenderDrawColor(renderer,90,60,30,255);SDL_RenderFillRect(renderer,&foot);}
 for(const auto& citizen:population.citizens){SDL_FRect body{citizen.position.x*32.f+9-cx,citizen.position.y*32.f+9-cy,14,14};if(citizen.faction=="Dwemer Guild")SDL_SetRenderDrawColor(renderer,180,125,65,255);else SDL_SetRenderDrawColor(renderer,170,165,90,255);SDL_RenderFillRect(renderer,&body);}
 label(10,10,"Time "+std::to_string(population.minute/60)+":"+ (population.minute%60<10?"0":"")+std::to_string(population.minute%60)+" | Reputation "+std::to_string(population.reputation));
 SDL_FRect creature{actor.position.x*32.f+7-cx,actor.position.y*32.f+7-cy,18,18};SDL_SetRenderDrawColor(renderer,actor.active()?170:80,110,60,255);SDL_RenderFillRect(renderer,&creature);
 label(10,80,"Space - Encounter / recover | Automaton "+std::to_string(actor.vitality));
 label(10,24,"F Greet | 1-3 Magic | 4-6 Tune | 7 Alchemy | 8 Attune");
 SDL_FRect resonator{230-cx,70-cy,20,20};SDL_SetRenderDrawColor(renderer,tech.unlocked?80:180,tech.unlocked?210:120,60,255);SDL_RenderFillRect(renderer,&resonator);
 if(tech.automaton){SDL_FRect bot{260-cx,80-cy,14,14};SDL_SetRenderDrawColor(renderer,200,170,70,255);SDL_RenderFillRect(renderer,&bot);}
 if(std::hypot(x-240,y-80)<48)label(10,52,"Tones "+std::to_string(tech.tones[0])+"/"+std::to_string(tech.tones[1])+"/"+std::to_string(tech.tones[2])+" | Target 1/3/2");
 if(magic.ward||magic.insight)label(10,66,"Active magical effect");
 if(!inventoryOpen)label(10,38,notice);
 SDL_FRect n{npc.x-cx-7,npc.y-cy-7,14,14};SDL_SetRenderDrawColor(renderer,120,165,180,255);SDL_RenderFillRect(renderer,&n);
 SDL_FRect direction{x-cx-2+(facing==1?7.f:facing==3?-7.f:0.f),y-cy-2+(facing==2?7.f:facing==0?-7.f:0.f),4,4};SDL_SetRenderDrawColor(renderer,255,240,180,255);SDL_RenderFillRect(renderer,&direction);
 auto bar=[&](float yy,float v,float max,Uint8 red,Uint8 green,Uint8 blue){SDL_FRect bg{10,yy,100,7};SDL_SetRenderDrawColor(renderer,35,35,35,255);SDL_RenderFillRect(renderer,&bg);bg.w=100*std::clamp(v/max,0.f,1.f);SDL_SetRenderDrawColor(renderer,red,green,blue,255);SDL_RenderFillRect(renderer,&bg);};
 bar(320,character.health,character.endurance*2.f,190,50,45);bar(332,character.magicka,character.intelligence*2.f,50,100,200);bar(344,character.stamina,character.endurance*2.f,65,170,80);
 label(125,344,"F5 Save | Esc Menu | Athletics "+std::to_string(character.skill[0]));
 if(inventoryOpen){
 SDL_FRect panel{30,25,580,285};SDL_SetRenderDrawColor(renderer,35,27,19,255);SDL_RenderFillRect(renderer,&panel);
 label(45,40,"INVENTORY | Weight "+std::to_string(bag.weight())+"/"+std::to_string(bag.capacity));
 label(45,60,"Item                  Bag  Chest Shop Ground");
 for(int i=0;i<6;++i){std::string name=chronicles::catalog[i].name;name.resize(20,' ');label(45,80+i*20,(i==selected?"> ":"  ")+name);label(235,80+i*20,std::to_string(bag.counts[i]));label(275,80+i*20,std::to_string(chest.counts[i]));label(325,80+i*20,std::to_string(merchant.counts[i]));label(375,80+i*20,std::to_string(ground.counts[i]));if(bag.equipped[0]==i||bag.equipped[1]==i)label(440,80+i*20,"Equipped");}
 label(45,205,"E Equip | G Drop | P Pick up | I Close");
 label(45,225,"Near artisan: T Take | R Store | B Buy | V Sell");
 label(45,245,"Price: "+std::to_string(chronicles::catalog[selected].price));
 label(45,270,notice);
 }
 if(journal||talking){
 SDL_FRect panel{20,25,600,285};SDL_SetRenderDrawColor(renderer,35,27,19,255);SDL_RenderFillRect(renderer,&panel);
 label(35,40,journal?"JOURNAL":"COUNCIL MESSAGES");
 if(journal){for(unsigned i=0;i<story.quests.size();++i){label(35,75+i*75,story.quests[i].title);label(35,95+i*75,i==0?(story.stage==2?"Completed":story.stage==1?"Activate resonator and report":"Choose an allegiance"):(story.sideDone?"Completed":"Collect two brass gears"));}label(35,235,"Allegiance: "+std::string(story.allegiance==1?"Kagrenac":story.allegiance==-1?"Dumac":"Undecided"));}
 else{for(unsigned i=0;i<dialogue.size()&&i<3;++i){auto pos=dialogue[i].find('|');if(pos!=std::string::npos){label(35,65+i*42,dialogue[i].substr(0,pos));label(35,80+i*42,dialogue[i].substr(pos+1));}}label(35,200,"1 Support research | 2 Support diplomacy");label(35,220,"3 Report resonance | 4 Deliver gears");}
 label(35,265,notice);label(35,285,"Esc Close");
 }else if(!inventoryOpen)label(10,94,"J Journal | H Council messages | M World map");
 if(worldMap){SDL_FRect panel{30,25,580,285};SDL_SetRenderDrawColor(renderer,35,27,19,255);SDL_RenderFillRect(renderer,&panel);label(45,40,"RESDAYN - Travel");for(int i=0;i<4;++i)label(45,80+i*40,std::to_string(i+1)+" - "+chronicles::regionNames[i]+(i==regions.current?" (Current)":""));label(45,270,"Esc Close");}
 if(!worldMap){for(int j=0;j<map.height();++j)for(int i=0;i<map.width();++i){SDL_FRect dot{float(550+i*2),float(10+j*2),2,2};SDL_SetRenderDrawColor(renderer,map.at(i,j)=='#'?120:60,75,45,255);SDL_RenderFillRect(renderer,&dot);}SDL_FRect marker{550+x/16,10+y/16,3,3};SDL_SetRenderDrawColor(renderer,255,220,100,255);SDL_RenderFillRect(renderer,&marker);}
 SDL_RenderPresent(renderer);SDL_Delay(1);
 }
 }
 }
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
