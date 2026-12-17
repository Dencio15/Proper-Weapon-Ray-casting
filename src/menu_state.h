#pragma once
struct MenuKeys {
    bool held[256] {};
    bool pressed[256] {};
    bool primed = false;
    void Update(const bool (&now)[256]) {
        for (int key = 0; key < 256; ++key) {
            pressed[key] = primed && now[key] && !held[key];
            held[key] = now[key];
        }
        primed = true;
    }
};
int MenuRow(int row, int direction, int count) { return (row + direction + count) % count; }
bool MenuBindingAllowed(int key, int other) {
    // Escape, Enter, arrows and F9 stay available for menu navigation.
    return key > 0 && key < 255 && key != other && key != 27 && key != 13 && key != 9 &&
           (key < 37 || key > 40) && key != 120;
}

constexpr int kMenuGroupStarts[] = {0,7,9,22,27,31};
constexpr int kMenuGroupCount=5;
int MenuGroup(int row) {
    for (int group=0;group<kMenuGroupCount;++group) if (row<kMenuGroupStarts[group+1]) return group;
    return kMenuGroupCount-1;
}
int MenuGroupMove(int row,int direction) {
    const int group=MenuGroup(row),start=kMenuGroupStarts[group],count=kMenuGroupStarts[group+1]-start;
    return start+MenuRow(row-start,direction,count);
}

enum class MenuEscapeAction {None,CancelBinding,Close};
struct MenuEscapeGate {
    bool held=false,consumed=false;
    MenuEscapeAction Update(bool open,bool capture,bool down,bool& suppress) {
        suppress=open || consumed;
        const bool press=down && !held;held=down;
        if(open && press){consumed=true;suppress=true;return capture?MenuEscapeAction::CancelBinding:MenuEscapeAction::Close;}
        if(!down)consumed=false;
        return MenuEscapeAction::None;
    }
};
