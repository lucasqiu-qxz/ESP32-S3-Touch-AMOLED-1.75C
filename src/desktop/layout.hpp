#pragma once
#include "catalog.hpp"
#include <Preferences.h>

namespace desk {
constexpr int count = sizeof(apps) / sizeof(apps[0]);
static_assert(count > 0 && count <= 24, "Launcher supports 1..24 applications");
inline Preferences prefs;
inline bool storeReady = false;

// Both settings and the home screen refer to stable catalog indices.
// Hidden items retain their place in order[], but consume no visible slot.
class Layout {
    int order[count]{}, visible[count]{};
    bool enabled[count]{};
    int used = 0;

    void rebuild() {
        used = 0;
        for (int index : order)
            if (enabled[index]) visible[used++] = index;
    }
    void commit() {
        rebuild();
        String data;
        for (int i : order) {
            data += enabled[i] ? '+' : '-';
            data += apps[i].id;
            data += ',';
        }
        if (!storeReady || prefs.putString(layoutKey,data) != data.length())
            notify("布局未保存");
        layoutChanged();
    }
public:
    static bool locked(int index) { return index>=0 && index<count && &apps[index].app == &app_settings; }
    void begin() {
        String data = storeReady ? prefs.getString(layoutKey, "") : String();
        int pos = 0, n = 0;
        bool known[count]{};
        while (pos < int(data.length()) && n < count) {
            int end = data.indexOf(',', pos);
            if (end < 0) break;
            if (data[pos]=='+' || data[pos]=='-') {
                auto id = data.substring(pos+1,end);
                for (int i=0; i<count; ++i) {
                    if (known[i] || id != apps[i].id) continue;
                    known[i] = true;
                    enabled[i] = locked(i) || data[pos]=='+';
                    order[n++] = i;
                    break;
                }
            }
            pos = end+1;
        }
        // New registrations appear at the end of an existing user layout.
        for (int i=0; i<count; ++i) if (!known[i]) {
            enabled[i] = true;
            order[n++] = i;
        }
        rebuild();
    }
    int size() const { return used; }
    int pages() const { return Grid{used}.pages(); }
    int at(int slot) const { return slot>=0 && slot<used ? visible[slot] : -1; }
    bool shown(int index) const { return index>=0 && index<count && enabled[index]; }
    void toggle(int index) {
        if (index < 0 || index >= count || locked(index)) return;
        enabled[index] = !enabled[index];
        commit();
    }
    void move(int from, int to) {
        if (from==to || at(from)<0 || at(to)<0) return;
        int held = visible[from];
        int step = to > from ? 1 : -1;
        for (int i=from; i!=to; i+=step) visible[i] = visible[i+step];
        visible[to] = held;
        int n = 0;
        for (int &index : order) if (enabled[index]) index = visible[n++];
        commit();
    }
};
inline Layout layout;
inline int appCount() { return count; }
inline const char *appName(int i) { return apps[i].name; }
inline bool appEnabled(int i) { return layout.shown(i); }
inline bool appLocked(int i) { return layout.locked(i); }
inline void toggleApp(int i) { layout.toggle(i); }
} // namespace desk
