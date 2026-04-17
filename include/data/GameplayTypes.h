#ifndef RIFTROGUE_GAMEPLAYTYPES_H
#define RIFTROGUE_GAMEPLAYTYPES_H

enum class MinionRole
{
    Melee,
    Caster,
    Siege
};

enum class MinionState
{
    Advancing,
    Forming,
    Holding,
    Attacking,
    Repositioning
};

#endif
