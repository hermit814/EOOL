#ifndef ZLIGHTWEIGHT_H
#define ZLIGHTWEIGHT_H

#include "xMemMgr.h"
#include "containers.h"

class zLightweightSystemBase
{
public:
    virtual void SceneSetup() {}
    virtual void Reset() {}
    virtual void Update(F32) {}
    virtual void Render() {}
    virtual void PostRender2d() const {}
    virtual void PostRender3d() const {}
    virtual void Exit() {}
};

#define MAX_LIGHTWEIGHT_SYSTEMS 10

class zLightweightManager
{
public:
    static void Setup();
    static void Exit();
    static void Reset();
    static void Update(F32 dt);
    static void Render();
    static void PostRender2d();
    static void PostRender3d();
    static void SceneSetup();
    static void RegisterLightweight(zLightweightSystemBase* newSystem);

    static S32 systemCount;
    static zLightweightSystemBase* system[MAX_LIGHTWEIGHT_SYSTEMS];
};

template <class T, S32 size>
class zLightweightSystem : public zLightweightSystemBase
{
    T object[size];
    zLightweightSystem** system;
    U32 current_id;

public:
    zLightweightSystem(zLightweightSystem** system) : system(system)
    {
        current_id = size;
        zLightweightManager::RegisterLightweight(this);
        T::Setup();
    }

    void Exit()
    {
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].Reset();
            }
            object[i].Destroy();
            object[i].SetUsed(false);
        }
        T::Exit();
        *system = NULL;
    }
    void Reset()
    {
        for (S32 i = 0; i < size; i++) {
            object[i].Reset();
            object[i].SetUsed(false);
        }
    }
    U32 Add(const T& new_object)
    {
        for (S32 i = 0; i < size; i++) {
            if (!object[i].IsUsed()) {
                object[i] = new_object;
                U32 id = current_id + i;
                object[i].id = id;
                U32 old_id = current_id;
                current_id += size;
                if (current_id < old_id) {
                    xASSERT_FMT_L(119, false, "Resetting lightweight id because we hit the 32 bit limit... This means %i allocations have been made. That's a lot!", 0xFFFFFFFF / size);
                    current_id = size;
                }
                return id;
            }
        }
        return 0;
    }
    T* Get(U32 handle)
    {
        U32 i = handle % size;
        if (object[i].IsHandle(handle)) {
            return &object[i];
        }
        return NULL;
    }

    T* GetIndex(U32 index)
    {
        xASSERT_L(138, index<size);
        return &object[index];
    }
    void Update(F32 dt)
    {
        T::StaticUpdate(dt);
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].Update(dt);
            }
        }
    }
    void Render()
    {
        T::RenderStart();
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].Render();
            }
        }
        T::RenderEnd();
    }
    void PostRender2d() const
    {
        T::PostRenderStart();
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].PostRender2d();
            }
        }
        T::PostRenderEnd();
    }
    void PostRender3d() const
    {
        T::PostRenderStart();
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].PostRender3d();
            }
        }
        T::PostRenderEnd();
    }
    void SceneSetup()
    {
        T::SceneSetup();
    }
};

template <class T, S32 size>
class zLightweight
{
    friend class zLightweightSystem<T, size>;

    bool used;
    U32 id;

public:
    static zLightweightSystem<T, size>*& GetSystem()
    {
        static zLightweightSystem<T, size>* system = NULL;
        if (system == NULL) {
            system = xMEMNEW(eMemMgrTag_Lightweight) zLightweightSystem<T, size>(&system);
        }
        return system;
    }

    zLightweight(bool used) : used(used) {}

    virtual void Render() const {}
    virtual void PostRender2d() const {}
    virtual void PostRender3d() const {}
    virtual void Update(F32) {}
    virtual void Destroy() {}
    virtual void Reset() {}

    static void StaticUpdate(F32) {}
    static void RenderStart() {}
    static void RenderEnd() {}
    static void PostRenderStart() {}
    static void PostRenderEnd() {}
    static void SceneSetup() {}
    static void Exit() { GetSystem() = NULL; }

    static U32 Add(const T& new_object)
    {
        return GetSystem()->Add(new_object);
    }

    static T* Get(U32 handle)
    {
        return GetSystem()->Get(handle);
    }

    static T* GetIndex(U32 index)
    {
        return GetSystem()->GetIndex(index);
    }

    bool IsUsed() const { return used; }

    bool IsHandle(U32 handle) const
    {
        return used && handle == id;
    }
    void SetUsed(bool value)
    {
        used = value;
    }
};

template <class T>
class zLightweightList : public zLightweightSystemBase
{
protected:
    typedef typename pool_list<T>::node_type node_type;

public:
    void Init(S32 size)
    {
        zLightweightManager::RegisterLightweight(this);
        pool_list_create(list, size, eMemMgrTag_Lightweight, NULL);
    }

    void Reset()
    {
        node_type* itr = list.begin(), * end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.Reset();
            }
            itr = itr->next;
        }
        list.clear();
    }

    void SceneSetup()
    {
        T::SceneSetup();

        node_type* currentNode = list.get_buffer(), * const endNode = currentNode + list.max_size();
        for (; currentNode != endNode; currentNode++) {
            currentNode->value.Setup();
        }
    }

    void Update(F32 dt)
    {
        node_type* itr = list.begin(), * end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.Update(dt);
                itr = itr->next;
            } else {
                node_type* next = itr->next;
                list.erase(itr);
                itr = next;
            }
        }
    }

    void Render()
    {
        for (node_type* itr = list.begin(), * end = list.end(); itr != end; itr = itr->next) {
            if (itr->value.IsActive()) {
                itr->value.Render();
            }
        }
    }

    void PostRender2d() const
    {
        for (node_type* itr = list.begin(), * end = list.end(); itr != end; itr = itr->next) {
            if (itr->value.IsActive()) {
                itr->value.PostRender2d();
            }
        }
    }

    void PostRender3d() const
    {
        for (node_type* itr = list.begin(), * end = list.end(); itr != end; itr = itr->next) {
            if (itr->value.IsActive()) {
                itr->value.PostRender3d();
            }
        }
    }

    void Exit()
    {
        node_type* currentNode = list.get_buffer(), * const endNode = currentNode + list.max_size();
        for (; currentNode != endNode; currentNode++) {
            currentNode->value.Exit();
        }
    }

    T* GetFree()
    {
        if (list.size() >= list.max_size()) {
            return NULL;
        }
        list.push_front();
        return &list.front();
    }

    S32 FreeCount()
    {
        return list.max_size() - list.size();
    }

    bool IsFull()
    {
        return list.size() >= list.max_size();
    }

protected:
    pool_list<T> list;
};

#if !RAT && !ROTU
namespace z
{
    class lightweight_system_base
    {
    public:
        virtual void scene_setup() = 0;
        virtual void reset() = 0;
        virtual void update(F32 dt) = 0;
        virtual void render() const = 0;
        virtual void post_render_2d() const = 0;
        virtual void post_render_3d() const = 0;
        virtual void exit() = 0;
    };

    namespace lightweight_manager
    {
        extern S32 system_count;
        extern lightweight_system_base* system[10];

        void setup();
        void exit();
        void reset();
        void update(F32 dt);
        void render();
        void post_render_2d();
        void post_render_3d();
        void scene_setup();
        void register_lightweight(lightweight_system_base* new_system);
    } // namespace lightweight_manager

    template <class T, S32 size>
    class lightweight_system : public lightweight_system_base
    {
        T object[size];
        lightweight_system** system;
        U32 current_id;

    public:
        lightweight_system(lightweight_system** system) : system(system)
        {
            current_id = size;
            lightweight_manager::register_lightweight(this);
            T::setup();
        }

        void exit()
        {
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].reset();
                }
                object[i].destroy();
                object[i].set_used(false);
            }
            T::exit();
            *system = NULL;
        }

        void reset()
        {
            for (S32 i = 0; i < size; i++) {
                object[i].reset();
                object[i].set_used(false);
            }
        }

        U32 add(const T& new_object)
        {
            for (S32 i = 0; i < size; i++) {
                if (!object[i].is_used()) {
                    object[i] = new_object;

                    U32 id = current_id + i;
                    object[i].lightweight<T, size>::id = id;

                    U32 old_id = current_id;
                    current_id += size;
                    if (current_id < old_id) {
                        current_id = size;
                    }
                    return id;
                }
            }
            return 0;
        }

        T* get(U32 handle)
        {
            U32 i = handle % size;
            if (object[i].is_handle(handle)) {
                return &object[i];
            }
            return NULL;
        }

        T* get_index(U32 index)
        {
            return &object[index];
        }

        void update(F32 dt)
        {
            T::static_update(dt);
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].update(dt);
                }
            }
        }

        void render() const
        {
            T::render_start();
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].render();
                }
            }
            T::render_end();
        }

        void post_render_2d() const
        {
            T::post_render_start();
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].post_render_2d();
                }
            }
            T::post_render_end();
        }

        void post_render_3d() const
        {
            T::post_render_start();
            for (S32 i = 0; i < size; i++) {
                if (object[i].is_used()) {
                    object[i].post_render_3d();
                }
            }
            T::post_render_end();
        }

        void scene_setup()
        {
            T::scene_setup();
        }
    };

    template <class T, S32 size>
    class lightweight
    {
        friend class lightweight_system<T, size>;

        bool used;
        U32 id;

    public:
        static lightweight_system<T, size>*& get_system()
        {
            static lightweight_system<T, size>* system = NULL;
            if (system == NULL) {
                system = xMEMNEW(eMemMgrTag_Lightweight) lightweight_system<T, size>(&system);
            }
            return system;
        }

        lightweight(bool used) : used(used) {}

        virtual void render() const {}
        virtual void post_render_2d() const {}
        virtual void post_render_3d() const {}
        virtual void update(F32) {}
        virtual void destroy() {}
        virtual void reset() {}

        static void static_update(F32) {}
        static void render_start() {}
        static void render_end() {}
        static void post_render_start() {}
        static void post_render_end() {}
        static void scene_setup() {}
        static void exit() { get_system() = NULL; }

        static U32 add(const T& new_object)
        {
            return get_system()->add(new_object);
        }

        static T* get(U32 handle)
        {
            return get_system()->get(handle);
        }

        static T* get_index(U32 index)
        {
            return get_system()->get_index(index);
        }

        bool is_used() const { return used; }

        bool is_handle(U32 handle) const
        {
            return used && handle == id;
        }

        void set_used(bool value)
        {
            used = value;
        }
    };
} // namespace z
#endif

#endif
