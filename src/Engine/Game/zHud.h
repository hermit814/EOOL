#ifndef ZHUD_H
#define ZHUD_H

#include "xBase.h"

namespace zHud {

class hud_element : public xBase
{
    friend class hud_system;

    hud_element* _next;

public:
    virtual void init();
    virtual void setup() {}
    virtual void update(F32) {}
    virtual void destroy() {}
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void handle_event(xBase*, U32, const F32*, xBase*, U32) {}
#if DEBUG || RELEASE
#if RAT
    inline virtual void add_tweaks(); // UNUSED
#else
    virtual void add_tweaks() {}
#endif
#endif
#if RAT || ROTU
    virtual void render() {}
#else
    virtual void reset() = 0;
#endif

    hud_element* next()
    {
        return _next;
    }

#if ROTU || ALLGAMES_SUPPORT // ADDED (evilengine, --allgames): for Rise of the Underminer's HUD meters
protected:
    char text[256]; // GUESSED NAME
#endif
};

class hud_system
{
    hud_element* elements;
#if !IN_JUL19
    S8 hide_count;
#endif
    bool last_paused;

    hud_system() {}

public:
#if RAT || ROTU
    void Startup();
    void Shutdown();
#else
    static void startup();
    static void shutdown();
#endif
    void init();
    void update(F32 dt);
    void render();
    void show();
    void hide();
    void add(hud_element* element);
    void destroy();
    static hud_system& instance();
#if !IN_JUL19
    bool is_shown() { return hide_count == 0; }
#endif

#if DEBUG || RELEASE
    virtual void add_tweaks();
#endif
};

} // namespace zHud

#endif
