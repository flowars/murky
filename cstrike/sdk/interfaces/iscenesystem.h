#pragma once
#include "../../utilities/memory.h"

class ClightDataQueue
{
public:
    char pad_0000[24]; // 0x0000
    void* light_data; // 0x0018
};

class CSceneSystem
{
public:
    void* CreateSceneObject(void* desc, __int64 zero_or_eight, __int64 mesh_flag, void* scene_world)
    {
        return MEM::CallVFunc<void*, 11U>(this, desc, zero_or_eight, mesh_flag, scene_world);
    }
    void* GetSceneObjectDesc(const char* desc_name)
    {
        return MEM::CallVFunc<void*, 17U>(this, desc_name);
    }
    //https://yougame.biz/threads/361387/page-2#post-3487881
    //4D 8B 81 ? ? ? ? 4D 8B 50 ? 49 8B 48 ? 49 2B CA 4C 85 EA
    char pad_0000[7944];
    ClightDataQueue* light_data_queue;
};