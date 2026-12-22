// Member functions of Game, kept separate from simulation and network code.
std::string lang(const char* en,const char* ru)const{return russianUI_?ru:en;}
void bind(Bounds box,std::function<void()> fn){actions_.push_back({box,std::move(fn)});}
void jump(int n=0){focus_=n;focusRing_=false;actions_.clear();input_.clear();}
void button(Bounds b,std::string_view text,std::function<void()> cb,bool chosen=false,bool enabled=true){
 bool active=chosen||((focusRing_||front_!=Front::Home||overlay_==Overlay::Pause)&&focus_==int(actions_.size())&&enabled);ui_.row(b,text,active,enabled,b.h<27);
 if(enabled)bind(b,std::move(cb));
}
void label(float x,float y,std::string_view s,Color c=cream,float scale=1){ui_.type(x,y,s,11.3f*scale,c);}
void heading(float x,float y,std::string_view s){ui_.title(x,y,s,22);}
void panel(std::string_view title,std::string_view index="FIELD RECORD  /  I",std::string_view folio="THE LOST DWEMER"){
 ui_.page(index,title,folio);
 button({640,394,106,23},lang("Esc   Close","Esc   Закрыть"),[this]{overlay_=Overlay::None;jump();});
}
void open(Overlay o){overlay_=overlay_==o?Overlay::None:o;jump(o==Overlay::Map||o==Overlay::Inventory||o==Overlay::Dialogue||o==Overlay::Resonator?1:0);}
void setFront(Front f){if(editing_)stopEdit();front_=f;jump();}
bool saveExists()const{std::error_code e;return !saveFile_.empty()&&std::filesystem::is_regular_file(saveFile_,e);}
void uiPrefs(bool write){
 if(saveFile_.empty())return;auto p=saveFile_.parent_path()/"interface-0.15.cfg";
 if(write){std::ofstream f(p);f<<"TES_UI 1 "<<russianUI_<<' '<<canvas_.lowEffects()<<' '<<sound_.muted()<<' '<<ui_.contrast<<'\n';}
 else{std::ifstream f(p);std::string magic;int v,ru,fx,mute,contrast;
 if(f>>magic>>v>>ru>>fx>>mute>>contrast&&magic=="TES_UI"&&v==1&&(ru==0||ru==1)&&(fx==0||fx==1)&&(mute==0||mute==1)&&(contrast==0||contrast==1)){
 russianUI_=ru;ui_.contrast=contrast;const char* env=SDL_getenv("CHRONICLES_LOW_FX");canvas_.setLowEffects(fx||(env&&std::string_view(env)=="1"));if(bool(mute)!=sound_.muted())sound_.toggle();}}
}
void uiLanguage(){russianUI_=!russianUI_;uiPrefs(true);}
void uiEffects(){canvas_.setLowEffects(!canvas_.lowEffects());uiPrefs(true);}
void uiSound(){sound_.toggle();uiPrefs(true);}
void uiBack(){
 if(front_==Front::Join){if(netActive()&&!netHost())leaveCoop();setFront(Front::Home);return;}
 if(front_==Front::Settings){setFront(Front::Home);if(fromPause_){screen_=Screen::Play;overlay_=Overlay::Pause;fromPause_=false;}return;}
 if(screen_==Screen::Creation){if(editing_)stopEdit();screen_=Screen::Menu;setFront(Front::Home);return;}
 if(screen_==Screen::Play){if(overlay_!=Overlay::None)overlay_=Overlay::None;else overlay_=Overlay::Pause;jump();return;}
 running_=false;
}
void settings(bool pause){fromPause_=pause;screen_=Screen::Menu;setFront(Front::Settings);}
void titleScreen(){if(netActive())leaveCoop();screen_=Screen::Menu;overlay_=Overlay::None;fromPause_=false;setFront(Front::Home);}
bool runFocused(){if(actions_.empty())return false;int n=std::clamp(focus_,0,int(actions_.size())-1);auto fn=actions_[n].invoke;actions_.clear();fn();return true;}
void moveFocus(int delta){if(actions_.empty())return;int n=int(actions_.size());focus_=(focus_+delta+n)%n;focusRing_=true;}
void setMouse(Vec2 p){for(size_t i=0;i<actions_.size();i++)if(actions_[i].rect.contains(p)){focus_=int(i);focusRing_=true;return;}}
void renderMenu(){
 ui_.backdrop(captureUI_?0.f:float(SDL_GetTicks()%160000)/1000.f,canvas_.lowEffects());
 if(front_==Front::Settings){renderSettings();return;}
 if(front_==Front::Join){renderJoin();return;}
 ui_.kicker(443,116,lang("THE FIRST ERA   /   CHAPTER I","ПЕРВАЯ ЭРА   /   ГЛАВА I"));
 ui_.title(440,132,lang("The Lost Dwemer","Пропавший двемер"),russianUI_?29:34);
 ui_.edge(443,188,750,.54f);
 auto line=[&](int row,std::string s,std::function<void()> fn,bool enabled=true){
  float y=204+row*25;bool on=enabled&&focus_==int(actions_.size());
  auto c=on?resonance::paper:enabled?resonance::silver:Color{110,117,112};
  if(on){ui_.diamond(740,y+10,3.8f,resonance::bronze);ui_.end(725,y-1,s,16,c,resonance::Face::Serif);}
  else ui_.end(725,y,s,14,c,resonance::Face::Serif);
  if(enabled)bind({440,y-1,311,24},std::move(fn));
 };
 line(0,lang("New journey","Новая игра"),[this]{newGame();jump();});
 line(1,lang("Continue","Продолжить"),[this]{load();jump();},saveExists());
 line(2,lang("Host a party","Создать группу"),[this]{hostCoop();jump();});
 line(3,lang("Join a party","Войти в группу"),[this]{setFront(Front::Join);});
 line(4,lang("Settings","Настройки"),[this]{settings(false);});
 line(5,lang("Quit","Выход"),[this]{running_=false;});
 if(!notice_.empty())ui_.end(746,377,resonance::Plate::fit(notice_,340,10),10,resonance::silver);
 ui_.diamond(31,417,8);ui_.diamond(31,417,3);ui_.kicker(50,409,"TES CHRONICLES");ui_.type(50,424,"THE RESONANT ARCHIVE   /   0.15",7.5f,resonance::grey,resonance::Face::Sans,.8f);
 ui_.end(750,420,lang("ARROWS  /  ENTER","СТРЕЛКИ  /  ENTER"),8,resonance::grey,resonance::Face::Sans,1);
}
void renderSettings(){
 ui_.page(lang("SYSTEM   /   04","СИСТЕМА   /   04"),lang("Settings","Настройки"),"TES CHRONICLES");
 auto entry=[&](int i,std::string name,std::string value,std::function<void()> cb){
  float y=114+i*48;button({52,y,695,40},name,std::move(cb));ui_.end(722,y+11,value,12,resonance::teal);
 };
 entry(0,lang("Interface language","Язык интерфейса"),russianUI_?"Русский":"English",[this]{uiLanguage();});
 entry(1,lang("Atmosphere & motion","Атмосфера и движение"),canvas_.lowEffects()?lang("Reduced","Минимум"):lang("Full","Полная"),[this]{uiEffects();});
 entry(2,lang("Audio","Звук"),sound_.muted()?lang("Muted","Выключен"):lang("Enabled","Включён"),[this]{uiSound();});
 entry(3,lang("Text contrast","Контраст текста"),ui_.contrast?lang("High","Высокий"):lang("Standard","Обычный"),[this]{ui_.contrast=!ui_.contrast;uiPrefs(true);});
 ui_.type(53,333,lang("Settings are saved on this device.","Настройки сохраняются на этом устройстве."),11,resonance::grey);
 button({52,394,170,24},lang("Esc   Back","Esc   Назад"),[this]{uiBack();});
}
bool overwriteAddress_=false;
void addressEdit(bool on){editing_=on;overwriteAddress_=on;if(window_){if(on)SDL_StartTextInput(window_);else SDL_StopTextInput(window_);}}
void renderJoin(){
 ui_.page(lang("EXPEDITION   /   CO-OP","ЭКСПЕДИЦИЯ   /   СЕТЬ"),lang("Join a party","Войти в группу"),"TCP / IPv4");
 ui_.kicker(53,122,lang("DIRECT CONNECTION","ПРЯМОЕ ПОДКЛЮЧЕНИЕ"));
 ui_.type(53,146,lang("Enter the host's address on your local network or VPN.","Введите адрес ведущего в локальной сети или VPN."),13,resonance::silver);
 button({52,191,694,40},endpoint_+(editing_?" |":""),[this]{addressEdit(!editing_);},editing_);
 ui_.type(53,245,lang("IPv4 or IPv4:port     /     Default port 25715","IPv4 или IPv4:порт     /     Порт по умолчанию: 25715"),10.5f,resonance::grey);
 button({52,282,260,36},lang("Connect","Подключиться"),[this]{addressEdit(false);joinCoop(endpoint_);});
 ui_.type(53,335,resonance::Plate::fit(netStatus(),684,11),11,resonance::teal);
 if(!notice_.empty())ui_.type(53,354,resonance::Plate::fit(notice_,684,11),11,resonance::silver);
 button({52,394,180,24},lang("Esc   Back","Esc   Назад"),[this]{uiBack();});
}
void renderCreation(){
 ui_.backdrop(0,true);
 ui_.page(lang("EXPEDITION   /   01","ЭКСПЕДИЦИЯ   /   01"),lang("Create a traveler","Создание героя"),"I  /  III");
 std::array<std::string,5> labels={lang("Name","Имя"),lang("Ancestry","Народ"),lang("Gender","Пол"),lang("Class","Класс"),lang("Origin","Родина")};
 std::array<std::string,5> values={draft_.name,std::string(races[draft_.race]),std::string(genders[draft_.gender]),std::string(classes[draft_.profession]),std::string(origins[draft_.origin])};
 if(russianUI_){
  const char* ancestry[]={"Двемер","Кимер","Норд","Альтмер","Босмер","Орсимер","Каджит","Аргонианин","Редгард","Нед"};
  const char* sex[]={"Мужской","Женский","Не указан"};const char* profession[]={"Механик","Учёный","Разведчик","Мистик"};const char* home[]={"Ресдайн","Скайрим","Странник"};
  values[1]=ancestry[draft_.race];values[2]=sex[draft_.gender];values[3]=profession[draft_.profession];values[4]=home[draft_.origin];}
 for(unsigned i=0;i<5;i++){float y=111+i*40;Bounds b{52,y,442,33};if(i==field_)canvas_.fill(b,{43,48,42});ui_.type(61,y+8,labels[i],11,resonance::grey);
  ui_.end(471,y+6,resonance::Plate::fit(values[i]+(i==0&&editing_?" |":""),265,14),14,resonance::paper,resonance::Face::Serif);
  bind(b,[this,i]{if(editing_)stopEdit();field_=i;if(!i){editing_=true;if(window_)SDL_StartTextInput(window_);}else cycle(1);});}
 ui_.edge(521,110,745,.6f);ui_.kicker(527,121,lang("CHARACTER RECORD","ПРОФИЛЬ ГЕРОЯ"));
 canvas_.atlasImage(sprites_[draft_.race==1?2:0],AtlasKind::Actor,0,2,{579,139,112,112});
 Character p=draft_;p.initialize();
 ui_.type(530,258,lang("Vitality","Здоровье"),11,resonance::grey);ui_.end(730,255,std::to_string(int(p.health)),15,resonance::paper);
 ui_.type(530,284,lang("Magicka","Магия"),11,resonance::grey);ui_.end(730,281,std::to_string(int(p.magicka)),15,resonance::teal);
 button({52,327,244,36},lang("Begin journey","Начать путешествие"),[this]{if(editing_)stopEdit();begin();jump();},field_==5);
 button({52,396,145,22},lang("Esc   Back","Esc   Назад"),[this]{uiBack();});ui_.end(742,402,lang("Arrows: select / change    Enter: confirm","Стрелки: выбрать / изменить    Enter: принять"),9,resonance::grey);
}
void pause(){
 ui_.page(lang("EXPEDITION   /   CAMP","ЭКСПЕДИЦИЯ   /   ЛАГЕРЬ"),lang("Pause menu","Меню паузы"),"TES CHRONICLES");
 button({52,127,470,36},lang("Resume journey","Вернуться в игру"),[this]{uiBack();});
 button({52,171,470,36},lang("Save journey","Сохранить игру"),[this]{save();},false,!netActive()||netHost());
 button({52,215,470,36},lang("Settings","Настройки"),[this]{settings(true);});
 button({52,259,470,36},lang("Controls","Управление"),[this]{open(Overlay::Help);});
 button({52,303,470,36},lang("Return to title","В главное меню"),[this]{titleScreen();});
 ui_.type(53,363,netActive()?lang("Online: the party continues while this menu is open.","Сетевая игра продолжается, пока открыто меню."):lang("Solo: the world is paused.","Одиночная игра приостановлена."),11,resonance::teal);
 ui_.end(746,400,"ESC",9,resonance::grey);
}
