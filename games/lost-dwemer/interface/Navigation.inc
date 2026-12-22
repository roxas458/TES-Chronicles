bool interfaceKey(SDL_Keycode k){
 if(front_==Front::Join&&editing_){
  if(k==SDLK_ESCAPE||k==SDLK_RETURN){addressEdit(false);if(k==SDLK_RETURN){focus_=1;focusRing_=true;}return true;}
  if(k==SDLK_BACKSPACE){if(overwriteAddress_){endpoint_.clear();overwriteAddress_=false;}else if(!endpoint_.empty())endpoint_.pop_back();return true;}
  if(k==SDLK_A&&(SDL_GetModState()&SDL_KMOD_CTRL)){endpoint_.clear();return true;}
  if(k==SDLK_V&&(SDL_GetModState()&SDL_KMOD_CTRL)){char* raw=SDL_GetClipboardText();if(raw){appendAddress(raw);SDL_free(raw);}return true;}
  return true;
 }
 if(screen_==Screen::Creation&&editing_)return false;
 if(k==SDLK_F3){uiLanguage();return true;}if(k==SDLK_F4){uiEffects();return true;}
 if(k==SDLK_F2){uiSound();return true;}
 if(k==SDLK_ESCAPE){uiBack();return true;}
 if(screen_==Screen::Creation){if(k==SDLK_TAB){field_=(field_+((SDL_GetModState()&SDL_KMOD_SHIFT)?5:1))%6;return true;}return false;}
 if(screen_==Screen::Play&&overlay_==Overlay::None)return false;
 if(screen_==Screen::Menu&&front_==Front::Home){if(k==SDLK_N){newGame();jump();return true;}if(k==SDLK_L){load();jump();return true;}}
 if(k==SDLK_TAB){moveFocus(SDL_GetModState()&SDL_KMOD_SHIFT?-1:1);return true;}
 if(overlay_==Overlay::Inventory&&(k==SDLK_UP||k==SDLK_DOWN)){shiftItem(k==SDLK_DOWN?1:-1);focusRing_=false;return true;}
 if(k==SDLK_UP||k==SDLK_DOWN){moveFocus(k==SDLK_DOWN?1:-1);return true;}
 if(k==SDLK_RETURN||k==SDLK_KP_ENTER){runFocused();return true;}
 return screen_==Screen::Menu||overlay_==Overlay::Pause;
}
void appendAddress(std::string_view s){if(overwriteAddress_){endpoint_.clear();overwriteAddress_=false;}for(char ch:s){if(endpoint_.size()>=63)break;if((ch>='0'&&ch<='9')||ch=='.'||ch==':')endpoint_+=ch;}}
bool captureInterface(std::string_view id,bool ru){
 captureUI_=true;russianUI_=ru;screen_=Screen::Menu;front_=Front::Home;
 if(id=="settings")front_=Front::Settings;else if(id=="join")front_=Front::Join;else if(id=="creation")newGame();
 else if(id!="menu"){
  if(!captureRegion("complex",480))return false;
  if(id=="inventory")open(Overlay::Inventory);else if(id=="journal")open(Overlay::Journal);else if(id=="map")open(Overlay::Map);
  else if(id=="pause")open(Overlay::Pause);else if(id=="dialogue")open(Overlay::Dialogue);else if(id=="resonator")open(Overlay::Resonator);else if(id=="controls")open(Overlay::Help);else if(id!="hud")return false;
 }
 render();return true;
}
