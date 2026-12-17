#include "../src/menu_state.h"
#include <cassert>
int main() {
    MenuKeys keys;
    bool state[256] {};
    state[120] = true;
    keys.Update(state);
    assert(!keys.pressed[120]);  // no accidental opening from a key held during startup
    state[120] = false; keys.Update(state);
    state[120] = true; keys.Update(state); assert(keys.pressed[120]);
    keys.Update(state); assert(!keys.pressed[120]);  // holding F9 cannot repeatedly open/close
    state[120] = false; state[81] = true; keys.Update(state);
    assert(keys.pressed[81] && !keys.pressed[120]);
    assert(MenuRow(0,-1,27)==26 && MenuRow(26,1,27)==0);
    assert(MenuBindingAllowed(81,69) && MenuBindingAllowed(5,6));
    assert(!MenuBindingAllowed(69,69) && !MenuBindingAllowed(120,69));
    assert(!MenuBindingAllowed(27,69) && !MenuBindingAllowed(13,69));
    assert(!MenuBindingAllowed(38,69) && !MenuBindingAllowed(255,69));
    assert(MenuGroup(0)==0 && MenuGroup(6)==0 && MenuGroup(7)==1);
    assert(MenuGroup(9)==2 && MenuGroup(21)==2 && MenuGroup(22)==3);
    assert(MenuGroupMove(0,-1)==6 && MenuGroupMove(6,1)==0);
    assert(MenuGroupMove(9,-1)==21 && MenuGroupMove(21,1)==9);
    assert(!MenuBindingAllowed(9,69));
    assert(MenuGroup(27)==4 && MenuGroup(30)==4 && MenuGroupMove(27,-1)==30);
    assert(kMenuGroupStarts[kMenuGroupCount]==31);
    MenuEscapeGate escape;bool suppress=false;
    assert(escape.Update(true,false,true,suppress)==MenuEscapeAction::Close && suppress);
    assert(escape.Update(false,false,true,suppress)==MenuEscapeAction::None && suppress);
    assert(escape.Update(false,false,false,suppress)==MenuEscapeAction::None && suppress);
    escape.Update(false,false,false,suppress);assert(!suppress);
    assert(escape.Update(true,true,true,suppress)==MenuEscapeAction::CancelBinding && suppress);
    assert(escape.Update(true,false,true,suppress)==MenuEscapeAction::None);
    escape.Update(true,false,false,suppress);
    assert(escape.Update(true,false,true,suppress)==MenuEscapeAction::Close);
}


