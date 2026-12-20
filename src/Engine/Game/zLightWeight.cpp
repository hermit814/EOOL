#include "xCommon.h"
#include "zLightWeight.h"

S32 zLightweightManager::systemCount;
zLightweightSystemBase* zLightweightManager::system[MAX_LIGHTWEIGHT_SYSTEMS];

void zLightweightManager::Setup()
{
    systemCount = 0;
}
void zLightweightManager::Exit()
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->Exit();
}
void zLightweightManager::Reset()
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->Reset();
}
void zLightweightManager::Update(F32 dt)
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->Update(dt);
}
void zLightweightManager::Render()
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->Render();
}
void zLightweightManager::PostRender2d()
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->PostRender2d();
}
void zLightweightManager::PostRender3d()
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->PostRender3d();
}
void zLightweightManager::SceneSetup()
{
    for (S32 i = 0; i < systemCount; i++)
        system[i]->SceneSetup();
}
void zLightweightManager::RegisterLightweight(zLightweightSystemBase* newSystem)
{
    xASSERT_FMT_L(62, systemCount < MAX_LIGHTWEIGHT_SYSTEMS, "Too many lightweight systems.  Increase lightweight limit.");
    system[systemCount] = newSystem;
    systemCount++;
}

#if !RAT && !ROTU
namespace z
{
    namespace lightweight_manager
    {
        S32 system_count = 0;
        lightweight_system_base* system[10];

        void setup()
        {
            system_count = 0;
        }

        void exit()
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->exit();
            }
        }

        void reset()
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->reset();
            }
        }

        void update(F32 dt)
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->update(dt);
            }
        }

        void render()
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->render();
            }
        }

        void post_render_2d()
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->post_render_2d();
            }
        }

        void post_render_3d()
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->post_render_3d();
            }
        }

        void scene_setup()
        {
            for (S32 i = 0; i < system_count; i++) {
                system[i]->scene_setup();
            }
        }

        void register_lightweight(lightweight_system_base* new_system)
        {
            system[system_count] = new_system;
            system_count++;
        }
    } // namespace lightweight_manager
} // namespace z
#endif
