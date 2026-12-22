std::string itemTitle(const ItemDefinition& d)const{
 if(!russianUI_)return d.name;
 const std::pair<std::string_view,std::string_view> names[]={{"coin","Монета Ресдайна"},{"robe","Льняная роба"},{"armor","Кираса механика"},{"blade","Бронзовый клинок"},{"tool","Инструмент мастера"},{"gear","Латунная шестерня"},{"ash_cloak","Пепельный плащ"},{"scholar_robe","Мантия учёного"},{"bronze_mail","Бронзовая кольчуга"},{"survey_rod","Мерная рейка"},{"artisan_hammer","Молот мастера"},{"resonance_crystal","Резонансный кристалл"},{"copper_ingot","Медный слиток"},{"ash_salt","Пепельная соль"},{"scrib_root","Корень скриба"},{"archive_tablet","Архивная табличка"},{"linen_roll","Рулон льна"},{"quartz","Осколок кварца"}};
 for(auto& [id,ru]:names)if(id==d.id)return std::string(ru);return d.name;
}
std::string regionName(unsigned n)const{
 const auto& r=pack_.regions[n];if(!russianUI_)return r.name;
 if(r.id=="complex")return "Резонансные залы";if(r.id=="city")return "Латунный город";if(r.id=="siphon")return "Угольный сифон";
 if(r.id=="settlement")return "Пепельное поселение";if(r.id=="mountain")return "Красная гора";if(r.id=="archive")return "Архив двух голосов";return r.name;
}
void hud(){
 if(overlay_!=Overlay::None)return;
 auto& c=session_.character;auto& r=session_.world.active();
 canvas_.fill({12,12,245,43},{8,13,14,230});canvas_.fill({12,12,2,43},resonance::bronze);
 ui_.kicker(23,16,lang("THE FIRST ERA","ПЕРВАЯ ЭРА"));ui_.type(22,28,regionName(session_.world.activeIndex()),16,resonance::paper,resonance::Face::Serif);
 canvas_.fill({645,12,143,120},{8,13,14,223});
 ui_.type(655,18,lang("Day ","День ")+std::to_string(session_.world.time()/1440+1),10,resonance::grey);
 ui_.end(775,17,timeText(r.population.minute),11,resonance::paper);miniMap();
 if(netActive()){canvas_.fill({270,12,302,20},{8,13,14,215});ui_.type(280,15,resonance::Plate::fit(netStatus(),248,10),10,resonance::teal);}
 canvas_.fill({12,390,226,48},{8,13,14,232});
 auto meter=[&](float y,std::string_view tag,float val,float max,Color col){
  ui_.type(21,y-3,tag,9,resonance::silver);canvas_.fill({43,y+4,141,3},{59,64,61});
  canvas_.fill({43,y+4,141*std::clamp(max>0?val/max:0.f,0.f,1.f),3},col);ui_.end(227,y-3,std::to_string(int(val)),9,resonance::silver);};
 meter(395,"HP",c.health,c.endurance*2.f,{197,108,91});meter(409,"MP",c.magicka,c.intelligence*2.f,{119,166,200});meter(423,"SP",c.stamina,c.endurance*2.f,{130,177,142});
 canvas_.fill({253,412,535,26},{8,13,14,232});
 const std::string acts[]={lang("I  Bag","I  Сумка"),lang("J  Journal","J  Журнал"),lang("M  Atlas","M  Карта"),lang("E  Talk","E  Речь"),lang("Esc  Menu","Esc  Меню")};
 for(int i=0;i<5;++i){
  auto fn=[this,i]{if(i==0)open(Overlay::Inventory);if(i==1)open(Overlay::Journal);if(i==2)open(Overlay::Map);if(i==3)interact();if(i==4)open(Overlay::Pause);};
  button({256+106.f*i,414,103,22},acts[i],fn);
 }
 std::string hint=notice_;if(hint.empty()&&nearArtisan())hint=lang("E   Speak to the artisan","E   Поговорить с мастером");else if(hint.empty()&&nearTech())hint=lang("E   Examine the resonator","E   Осмотреть резонатор");
 if(!hint.empty()){auto text=resonance::Plate::fit(hint,501,10.5f);float width=resonance::Plate::width(text,10.5f);canvas_.fill({254,389,width+22,21},{8,13,14,219});ui_.type(264,392,text,10.5f,resonance::paper);}
 if(session_.character.health<=0){canvas_.fill({214,148,375,110},{10,15,17,248});ui_.title(234,162,lang("Journey ended","Путь окончен"),23);button({231,210,161,29},lang("Load save","Загрузить"),[this]{load();},false,!netActive());button({400,210,161,29},lang("Main menu","В главное меню"),[this]{titleScreen();});}
 if(touchMode_&&c.health>0){button({669,321,117,30},lang("Encounter","Бой"),[this]{encounter();});button({669,355,117,29},lang("Heal","Лечение"),[this]{spell(0);});if(input_.usingTouch()){auto o=input_.touchOrigin();canvas_.outline({o.x-30,o.y-30,60,60},{222,184,102,150});}}
}
void inventory(){
 panel(lang("Inventory","Снаряжение"),lang("FIELD BOOK   /   01","ПОЛЕВОЙ ЖУРНАЛ   /   01"),"I  /  III");
 auto& b=session_.bag;auto& r=session_.world.active();bool nearby=nearArtisan();if(b.counts.empty())return;
 selected_=std::min(selected_,unsigned(b.counts.size()-1));int i=int(selected_);
 auto& itemDef=(*b.definitions)[i];ui_.kicker(53,115,lang("PACK CONTENTS","СОДЕРЖИМОЕ СУМКИ"));
 ui_.end(389,116,std::to_string(b.weight())+" / "+std::to_string(b.capacity),10,resonance::teal);
 ui_.edge(52,137,392,.6);ui_.edge(415,137,746,.6);ui_.kicker(416,115,lang("ITEM RECORD","О ПРЕДМЕТЕ"));
 unsigned start=selected_>4?selected_-4:0;unsigned maxStart=b.counts.size()>8?unsigned(b.counts.size()-8):0;start=std::min(start,maxStart);
 for(unsigned j=start;j<b.counts.size()&&j<start+8;++j){float y=145+(j-start)*25;
  Bounds row{52,y,340,23};ui_.row(row,itemTitle((*b.definitions)[j]),j==selected_||(focusRing_&&focus_==int(actions_.size())),true,true);
  ui_.end(380,y+5,std::to_string(b.count(int(j))),10,j==selected_?resonance::paper:resonance::grey);
  bind(row,[this,j]{selected_=j;});
 }
 ui_.title(415,150,resonance::Plate::fit(itemTitle(itemDef),323,21,resonance::Face::Serif),21);
 ui_.type(416,188,lang("Weight","Масса")+": "+std::to_string(itemDef.weight)+"       "+lang("Value","Цена")+": "+std::to_string(itemDef.price),11,resonance::silver);
 ui_.type(416,211,lang("Chest","Сундук")+": "+std::to_string(r.chest.count(i))+"    "+lang("Shop","Лавка")+": "+std::to_string(r.merchant.count(i))+"    "+lang("Ground","Земля")+": "+std::to_string(r.ground.count(i)),10.5f,resonance::grey);
 if(b.equipped[0]==i||b.equipped[1]==i)ui_.type(416,235,lang("Equipped","Надето"),11,resonance::teal);
 struct Cmd{char key;const char* en;const char* ru;};
 static constexpr Cmd cmds[]={{'e',"Equip","Надеть"},{'g',"Drop","Выложить"},{'p',"Pick up","Поднять"},{'t',"Take","Взять"},{'r',"Store","В сундук"},{'b',"Buy","Купить"},{'v',"Sell","Продать"}};
 for(int j=0;j<7;j++){auto cmd=cmds[j];button({414+float(j%3)*111,260+float(j/3)*28,108,24},std::string(1,char(cmd.key-'a'+'A'))+"  "+lang(cmd.en,cmd.ru),[this,cmd]{item(cmd.key);},false,j<3||nearby);}
 button({52,351,81,24},lang("Previous","Назад"),[this]{shiftItem(-1);});button({139,351,81,24},lang("Next","Далее"),[this]{shiftItem(1);});
 ui_.type(54,400,nearby?lang("Artisan's stock available.","Обмен с мастером доступен."):lang("Find an artisan to trade or use storage.","Для торговли и доступа к сундуку найдите мастера."),10,resonance::grey);
}
void shiftItem(int n){auto count=int(session_.bag.counts.size());if(count)selected_=unsigned((int(selected_)+n+count)%count);}
void journal(){
 panel(lang("Journal","Журнал"),lang("FIELD BOOK   /   02","ПОЛЕВОЙ ЖУРНАЛ   /   02"),"II  /  III");
 auto& v=session_.story;const int stage=std::clamp(v.at("stage"),0,4);
 std::string titles[]={lang("A voice in brass","Голос в латуни"),lang("Three frequencies","Три частоты"),lang("The eastern pump","Восточный насос"),lang("Two voices","Два голоса"),lang("A sealed record","Запечатанная запись")};
 std::string objectives[]={lang("Find a council artisan and choose a path.","Найди мастера совета и выбери свой путь."),lang("Tune the device in the Halls and report back.","Настрой прибор в Залах и сообщи мастеру."),lang("Tune the eastern pump. Return to the keeper.","Настрой восточный насос и вернись к хранителю."),lang("Carry the echo to the Archive's reading court.","Доставь эхо в читальный зал Архива."),lang("The council's record is sealed.","Запись совета запечатана.")};
 ui_.kicker(53,116,lang("MAIN CHRONICLE","ОСНОВНАЯ ИСТОРИЯ"));ui_.title(52,142,titles[stage],23);
 ui_.type(54,183,objectives[stage],12,resonance::silver);
 const auto ending=std::clamp(v.at("ending"),0,3);std::string fates[]={lang("Earn the trust of both factions.","Заслужи доверие обеих фракций."),lang("The Guild keeps the tonal record.","Запись осталась у Гильдии."),lang("The Delegation keeps the record.","Запись передана Делегации."),lang("Both sides signed the open charter.","Обе стороны подписали хартию.")};
 ui_.type(54,207,fates[ending],11,resonance::grey);
 ui_.kicker(520,115,lang("FACTION STANDING","ОТНОШЕНИЯ"));ui_.type(520,146,lang("Guild","Гильдия"),12);ui_.end(735,146,std::to_string(session_.guildFavor()),12,resonance::teal);
 ui_.type(520,172,lang("Delegation","Делегация"),12);ui_.end(735,172,std::to_string(session_.envoyFavor()),12,resonance::teal);
 ui_.edge(52,241,747,.72);ui_.kicker(53,253,lang("REGIONAL REQUESTS","ПОРУЧЕНИЯ"));
 std::string subs[]={lang("Workshop: deliver two brass gears to an artisan.","Мастерская: отдай мастеру две латунные шестерни."),lang("Guild survey: bring a crystal from the Ember Siphon chest.","Разведка: принеси кристалл из сундука Угольного сифона."),lang("Ashland well: bring copper from the Siphon and salt from the Archive.","Колодец: принеси медь из Сифона и соль из Архива.")};
 const char* keys[]={"side","survey","well"};for(int n=0;n<3;n++){auto y=280+n*29.f;bool done=v.at(keys[n])!=0;ui_.diamond(58,y+7,3,done?resonance::teal:resonance::grey);ui_.type(73,y,subs[n],11,done?resonance::teal:resonance::silver);if(done)ui_.end(743,y,lang("Complete","Готово"),10,resonance::teal);}
 ui_.type(54,400,lang("Current path: ","Текущий путь: ")+(v.at("allegiance")==1?lang("Research","Исследование"):v.at("allegiance")==-1?lang("Diplomacy","Дипломатия"):lang("Undecided","Не выбран")),10,resonance::grey);
}
void map(){
 panel(lang("Travel atlas","Атлас путешествий"),lang("FIELD BOOK   /   03","ПОЛЕВОЙ ЖУРНАЛ   /   03"),"III  /  III");
 ui_.kicker(53,116,lang("DESTINATIONS","МЕСТА НАЗНАЧЕНИЯ"));ui_.kicker(405,116,lang("REGIONAL SURVEY","СХЕМА РЕГИОНА"));
 if(pack_.regions.empty())return;unsigned active=session_.world.activeIndex(),display=active;
 if(focusRing_&&focus_>0&&unsigned(focus_-1)<pack_.regions.size())display=unsigned(focus_-1);
 for(unsigned j=0;j<pack_.regions.size()&&j<7;++j){float y=141+j*33.f;button({52,y,323,28},std::to_string(j+1)+"    "+regionName(j)+(active==j?"   *":""),[this,j]{travel(j);},j==display);}
 const auto& r=session_.world.region(display);auto* t=minimaps_[display];
 canvas_.fill({405,146,337,178},{18,26,26});
 if(t){float sc=std::min(310.f/r.map.width(),154.f/r.map.height());Bounds b{573-r.map.width()*sc/2,235-r.map.height()*sc/2,r.map.width()*sc,r.map.height()*sc};canvas_.image(t,b);
  if(display==active)ui_.diamond(b.x+session_.player.x/32*sc,b.y+session_.player.y/32*sc,4,resonance::paper);}
 ui_.type(406,335,regionName(display),16,resonance::paper,resonance::Face::Serif);
 ui_.type(54,400,lang("Select a destination, or press its number to travel.","Выбери пункт назначения или нажми его номер."),10,resonance::grey);
}
