#pragma once
#include <cstddef>

class c_base_entity;
class c_base_combat_weapon;

// Определение матрицы, если его нет
typedef float matrix3x4_t[3][4];

struct mstudiobbox_t
{
    int         bone;
    int         group;
    c_vector    bb_min;
    c_vector    bb_max;
    int         hitbox_name_index;
    int	        unused[8];
};

struct mstudiobone_t
{
    int sznameindex;
    inline char* const pszName(void) const
    {
        return ((char*)this) + sznameindex;
    }
    int parent;         // parent bone index
    int bonecontroller[6];

    c_vector pos;
    float quat[4];
    c_vector rot;
    c_vector posscale;
    c_vector rotscale;

    matrix3x4_t poseToBone;  // Используем matrix3x4_t, НЕ c_matrix3x4
    float qAlignment[4];
    int flags;
    int proctype;
    int procindex;
    mutable int physicsbone;
    int surfacepropidx;
    inline char* const pszSurfaceProp(void) const
    {
        return ((char*)this) + surfacepropidx;
    }
    int contents;
    int unused[8];
};

struct mstudiohitboxset_t
{
    int sz_name_index;
    int num_hitboxes;
    int hitbox_index;

    mstudiobbox_t* hitbox(int i) const
    {
        if (i < 0 || i >= num_hitboxes)
            return nullptr;
        return (mstudiobbox_t*)(((unsigned char*)this) + hitbox_index) + i;
    };
};

struct studiohdr_t
{
    int         id;
    int         version;
    long        checksum;
    char        name[64];
    int         length;
    c_vector    eye_pos;
    c_vector    illum_position;
    c_vector    hull_min;
    c_vector    hull_max;
    c_vector    view_bb_min;
    c_vector    view_bb_max;
    int         flags;
    int         num_bones;
    int         boneindex;
    int         num_bone_controllers;
    int         bone_controller_index;
    int         num_hitbox_sets;
    int         hitbox_set_index;

    inline mstudiobone_t* pBone(int i) const
    {
        if (i < 0 || i >= num_bones)
            return nullptr;
        return (mstudiobone_t*)(((unsigned char*)this) + boneindex) + i;
    };

    mstudiohitboxset_t* hitbox_set(int i) const
    {
        if (i < 0 || i >= num_hitbox_sets)
            return nullptr;
        return (mstudiohitboxset_t*)(((unsigned char*)this) + hitbox_set_index) + i;
    };
};

// client.dll SHA-256 c58a877adb2f85eed62f08be3d69c9fbc5700308d474988b91bfe5de9921b2dd.
// TraceToStudio at RVA 0x191440 establishes these strides and offsets.
static_assert(sizeof(mstudiobbox_t) == 68);
static_assert(offsetof(mstudiobbox_t, bb_min) == 8);
static_assert(offsetof(mstudiobbox_t, bb_max) == 20);
static_assert(sizeof(mstudiobone_t) == 216);
static_assert(offsetof(mstudiobone_t, physicsbone) == 172);
static_assert(offsetof(mstudiobone_t, surfacepropidx) == 176);
static_assert(offsetof(mstudiobone_t, contents) == 180);
static_assert(offsetof(mstudiohitboxset_t, num_hitboxes) == 4);
static_assert(offsetof(mstudiohitboxset_t, hitbox_index) == 8);
static_assert(offsetof(studiohdr_t, num_bones) == 156);
static_assert(offsetof(studiohdr_t, boneindex) == 160);
