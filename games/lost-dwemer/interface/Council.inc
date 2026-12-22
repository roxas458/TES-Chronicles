void dialogue(){
 panel(lang("Council of Artisans","Совет мастера"),lang("VOICES   /   COUNCIL","ГОЛОСА   /   СОВЕТ"),"IV  /  VI");
 const auto& id=pack_.regions[session_.world.activeIndex()].id;
 std::string lead=lang("A voice travels through the brass frame.","Латунная рама передаёт далёкий голос.");
 std::string hint=lang("Bring two gears for the workshop, or consult your journal.","Принеси в мастерскую две шестерни. Остальное ищи в журнале.");
 if(id=="siphon"){lead=lang("Water is rising through the old pressure pipes.","Вода поднимается по старым трубам.");hint=lang("Tune the eastern pump. Return to the entrance keeper.","Настрой восточный насос и вернись к хранителю у входа.");}
 if(id=="archive"){lead=lang("Two seals lie on the reading table.","На столе лежат две печати.");hint=lang("Both delegations must trust you before they will sign.","Обе стороны подпишут хартию, только если доверяют тебе.");}
 if(id=="city"){lead=lang("The Guild needs a crystal from the Ember Siphon.","Гильдии нужен кристалл из Угольного сифона.");hint=lang("Check the siphon keeper's supply chest.","Проверь сундук хранителя Сифона.");}
 if(id=="settlement"){lead=lang("The settlement's well has cracked.","Колодец в поселении дал трещину.");hint=lang("Find copper at the Siphon and ash salt at the Archive.","Найди медь в Сифоне и пепельную соль в Архиве.");}
 ui_.title(53,115,lead,17);ui_.type(54,146,hint,11,resonance::grey);
 auto choices=councilChoices();if(choices.empty())ui_.type(54,194,lang("No council business here right now.","Поручений совета сейчас нет."),12,resonance::silver);
 const std::pair<std::string_view,std::string_view> names[]={{"research","Поддержать исследование резонанса"},{"diplomacy","Поддержать дипломатическую миссию"},{"report","Доложить об успешном резонансе"},{"delivery","Передать две латунные шестерни"},{"relay","Записать эхо восточного насоса"},{"survey_sample","Передать кристалл Гильдии"},{"supply_well","Починить колодец медью и пепельной солью"},{"seal_guild","Доверить запись Гильдии"},{"seal_envoys","Доверить запись Делегации"},{"seal_compact","Открыть запись под общей хартией"}};
 for(size_t row=0;row<choices.size()&&row<5;row++){auto idx=choices[row];auto& o=session_.dialogue.options()[idx];std::string title=o.label;if(russianUI_)for(auto& [key,ru]:names)if(key==o.id)title=ru;
 button({52,173+row*29.f,693,26},std::to_string(row+1)+"    "+title,[this,idx]{choose(idx);});}
 button({52,332,357,33},lang("Open trade and storage","Открыть торговлю и сундук"),[this]{open(Overlay::Inventory);});
 ui_.type(54,400,lang("Council decisions are final.","Решения совета окончательны."),10,resonance::grey);
}
void resonator(){
 panel(lang("Tonal resonator","Тональный резонатор"),lang("CLOCKWORK   /   TONALITY","МЕХАНИЗМ   /   ТОНАЛЬНОСТЬ"),"V  /  VI");
 ui_.type(54,113,lang("Align the three frequencies to 1 / 3 / 2.","Настрой три частоты на 1 / 3 / 2."),12,resonance::silver);
 for(int i=0;i<3;i++){float x=52+i*235;canvas_.fill({x,149,223,119},{22,30,30});ui_.edge(x,149,x+223,.7);ui_.kicker(x+13,162,lang("FREQUENCY ","ЧАСТОТА ")+std::to_string(i+1));
 ui_.title(x+13,182,std::to_string(session_.tech().tones[i]),30);button({x+9,230,204,27},std::to_string(i+4)+"   "+lang("Tune","Настроить"),[this,i]{tune(i);},false,!session_.tech().unlocked);}
 ui_.type(54,284,session_.tech().unlocked?lang("Network synchronized.","Система синхронизирована."):lang("Waiting for alignment.","Ожидание настройки."),12,resonance::teal);
 button({52,327,320,34},lang("7   Alchemy","7   Алхимия"),[this]{brew();});button({402,327,342,34},lang("8   Attune equipment","8   Зачаровать предмет"),[this]{enchant();});
}
void help(){
 panel(lang("Controls","Управление"),lang("REFERENCE   /   INPUT","СПРАВКА   /   ВВОД"),"VI  /  VI");
 const char* keys[]={"W A S D","E / F","Space","1 / 2 / 3","I / J / M","F5 / F9","F2 / F3 / F4","Esc"};
 std::string desc[]={lang("Move. A controller stick or a touch drag also works.","Ходьба. Можно использовать стик или сенсорный экран."),lang("Interact with a nearby citizen or mechanism.","Обратиться к жителю или осмотреть механизм."),lang("Fight or recover automaton components.","Вступить в бой или забрать детали автоматона."),lang("Restoration, insight and protective ward.","Лечение, озарение и защитный оберег."),lang("Inventory, journal and travel atlas.","Снаряжение, журнал и атлас."),lang("Save / load the host's campaign or solo journey.","Сохранить / загрузить кампанию ведущего или одиночную игру."),lang("Audio, language and atmosphere.","Звук, язык и эффекты."),lang("Close panel or open the pause menu.","Закрыть раздел или открыть меню паузы.")};
 for(int i=0;i<8;i++){float y=111+i*27.f;ui_.type(55,y,keys[i],11,resonance::teal);ui_.type(199,y,desc[i],11,resonance::silver);}
 button({52,339,180,30},lang("Title screen","Главное меню"),[this]{titleScreen();});button({250,339,185,30},lang("Settings","Настройки"),[this]{settings(true);});
}
