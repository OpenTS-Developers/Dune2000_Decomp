/* Standalone compiler probes. Field offsets and types here describe PSX observations only. */
typedef unsigned char Byte;

typedef struct {
    Byte prefix[12];
    long currentStrength;
    Byte other[12];
    Byte task;
    Byte state[9];
    Byte occupied, mode, defenceAreaIndex;
} Group;

typedef struct {
    Byte prefix[0x6a4];
    Group groups[32];
    Byte gap[0x1988 - 0x6a4 - 44 * 32];
    unsigned long emergencyRate, unknown, maxStrength, other[2], delay, rate;
    Byte tail[0x1a69 - 0x19a4];
    Byte emergency, flags[2], useMax;
} AI;

typedef struct {
    int x, y;
} Unit;

/* 0x8001EC80 */
int GetFacingFromAngle(int angle, Byte clockwise)
{
    if (clockwise)
        angle = (angle + 36) % 32;
    else
        angle = (angle + 28) % 32;
    return angle;
}

/* 0x800205F8 */
Byte ShouldIBuildNow(AI *ai, int unused)
{
    unsigned long rate = ai->emergency ? ai->emergencyRate : ai->rate;
    ai->delay++;
    if (ai->delay >= rate) {
        ai->delay = 0;
        return 1;
    }
    return 0;
}

/* 0x80020DB0 */
Byte FindFirstFreeGroup(AI *ai)
{
    Byte group;
    for (group = 1; group < 32; ++group)
        if (!ai->groups[group].occupied) return group;
    return 0;
}

/* 0x800241A0 */
int GetPercentage(AI *ai, Byte group, Byte percentage)
{
    if (ai->useMax) return (int)(ai->maxStrength * percentage / 100);
    return ai->groups[group].currentStrength * percentage / 100;
}

/* 0x80026B10 */
Byte NumberOfGroupsDoingTask(AI *ai, Byte task)
{
    Byte count = 0, group;
    for (group = 0; group < 32; ++group)
        if (ai->groups[group].occupied && ai->groups[group].task == task) ++count;
    return count;
}

/* 0x8002951C */
signed char GetDefendGroupId(AI *ai, Byte area)
{
    signed char result = -1;
    Byte group;
    for (group = 0; group < 32; ++group)
        if (ai->groups[group].occupied && ai->groups[group].task == 15 && ai->groups[group].defenceAreaIndex == area)
            result = (signed char)group;
    return result;
}

/* 0x8002B7D4 */
int DistanceBetweenUnits(Unit *first, Unit *second)
{
    int x = (first->x - second->x) >> 21;
    int y = (first->y - second->y) >> 21;
    return x * x + y * y;
}

/* 0x80032890 */
Byte IsInRange(unsigned short x, unsigned short y, unsigned short targetX, unsigned short targetY, unsigned short range)
{
    int dx = x - targetX;
    int dy = y - targetY;
    return (int)((unsigned)range * range) >= (int)((unsigned)dx * dx + (unsigned)dy * dy);
}

typedef struct {
    Byte prefix[0x86];
    Byte artHeight, artWidth;
    Byte tail[132];
} BuildingAttributes;

typedef struct {
    unsigned long flags;
    unsigned short tileIndex;
    Byte other[2];
} Cell;

extern BuildingAttributes buildingAttributes[];
extern struct {
    int width, height;
    Cell map[4096]; /* Probe extent only. The original capacity is not established here. */
} gameMap;
extern unsigned short cellRows[];

/* 0x80044360 */
void AddSkirt(Byte x, Byte y, Byte type)
{
    Byte width, depth;
    Byte height = buildingAttributes[type].artHeight >> 5;
    unsigned short bareTile, concreteTile;
    Byte row, column;
    switch (buildingAttributes[type].artWidth >> 5) {
    case 2:
        width = 2;
        depth = 2;
        bareTile = 617;
        concreteTile = 649;
        break;
    case 3:
        width = 3;
        depth = 2;
        bareTile = 611;
        concreteTile = 643;
        break;
    default:
        return;
    }
    y += height - depth;
    for (row = 0; row < depth; ++row) {
        for (column = 0; column < width; ++column) {
            if (gameMap.map[x + column + cellRows[y + row]].flags & 0x800)
                gameMap.map[x + column + cellRows[y + row]].tileIndex = column + concreteTile + 20 * row;
            else
                gameMap.map[x + column + cellRows[y + row]].tileIndex = column + bareTile + 20 * row;
        }
    }
}
