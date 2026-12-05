// Warband's SDL-backed DXUtil timer (0x10e03b0).

enum TIMER_COMMAND
{
    TIMER_RESET,
    TIMER_START,
    TIMER_STOP,
    TIMER_ADVANCE,
    TIMER_GETABSOLUTETIME,
    TIMER_GETAPPTIME,
    TIMER_GETELAPSEDTIME
};

extern "C" unsigned long long SDL_GetPerformanceCounter();
extern "C" unsigned int SDL_GetTicks();

// The timer's scratch state lives in the .bss run that starts at
// pre_target_agent_position (0x44df0f0) in the target; naming the accesses
// after that symbol keeps the fuzzer's data references on the target's
// addresses. The "advance pending" flag sits 4 bytes into
// average_sb_check_interval (0x19dcd48).
extern long long pre_target_agent_position[]; // 0x44df0f0
extern int average_sb_check_interval[];       // 0x19dcd48

#define TIMER_D(i) (*(double *)&pre_target_agent_position[(i)])
#define TIMER_L(i) pre_target_agent_position[(i)]
#define TIMER_I(i) (((int *)pre_target_agent_position)[(i)])
#define ADVANCE_FLAG average_sb_check_interval[1]

// WBRE_WIP _Z12DXUtil_Timer13TIMER_COMMAND: identical statements, globals and call sequence; GCC 5.4 [demoted seed=0xba46567f13df10c3: run #5 (zero): return (xmm01) differs: target=0xa00000000000000000000000 vs ours=0x0]
// combines the counter/value selection into sete/or + cmove instead of three separate branches, keeps the
// uninitialised value in xmm1 across the SDL_GetTicks call instead of spilling 0.0 to a stack slot, and
// drops the 0x10-byte frame entirely.
double DXUtil_Timer(TIMER_COMMAND command)
{
    if (TIMER_I(28) != 0) // 0x44df160: initialised path
    {
        long long counter = TIMER_L(11); // 0x44df148
        if (counter == 0 || command == TIMER_START || command == TIMER_GETABSOLUTETIME)
            counter = (long long)SDL_GetPerformanceCounter();
        if (command == TIMER_GETELAPSEDTIME)
        {
            long long elapsed = counter - TIMER_L(10); // 0x44df140
            TIMER_L(10) = counter;
            return (double)elapsed / (double)TIMER_L(13); // 0x44df158: frequency
        }
        if (command == TIMER_GETAPPTIME)
            return (double)(counter - TIMER_L(9)) / (double)TIMER_L(13); // 0x44df138
        if (command == TIMER_RESET)
        {
            TIMER_L(9) = counter;
            TIMER_L(10) = counter;
            TIMER_L(11) = 0;
            ADVANCE_FLAG = 0;
            return 0.0;
        }
        if (command == TIMER_START)
        {
            if (ADVANCE_FLAG != 0)
                TIMER_L(9) += counter - TIMER_L(11);
            TIMER_L(11) = 0;
            TIMER_L(10) = counter;
            ADVANCE_FLAG = 0;
            return 0.0;
        }
        if (command == TIMER_STOP)
        {
            if (ADVANCE_FLAG == 0)
            {
                TIMER_L(11) = counter;
                TIMER_L(10) = counter;
                ADVANCE_FLAG = 1;
            }
            return 0.0;
        }
        if (command == TIMER_ADVANCE)
        {
            TIMER_L(11) += TIMER_L(13) / 10;
            return 0.0;
        }
        if (command == TIMER_GETABSOLUTETIME)
            return (double)counter / (double)TIMER_L(13);
        return -1.0;
    }

    double value = TIMER_D(8); // 0x44df130
    if (value == 0.0 || command == TIMER_START || command == TIMER_GETABSOLUTETIME)
        value = (double)SDL_GetTicks() * 0.001;
    if (command == TIMER_GETELAPSEDTIME)
    {
        double elapsed = value - TIMER_D(7); // 0x44df128
        TIMER_D(7) = value;
        return elapsed;
    }
    if (command == TIMER_GETAPPTIME)
        return value - TIMER_D(6); // 0x44df120
    if (command == TIMER_RESET)
    {
        TIMER_D(6) = value;
        *(long long *)&pre_target_agent_position[8] = 0;
        ADVANCE_FLAG = 0;
        TIMER_D(7) = value;
        return 0.0;
    }
    if (command == TIMER_START)
    {
        if (ADVANCE_FLAG != 0)
            TIMER_D(6) += value - TIMER_D(8);
        *(long long *)&pre_target_agent_position[8] = 0;
        TIMER_D(7) = value;
        ADVANCE_FLAG = 0;
        return 0.0;
    }
    if (command == TIMER_STOP)
    {
        if (ADVANCE_FLAG == 0)
        {
            TIMER_D(8) = value;
            ADVANCE_FLAG = 1;
            TIMER_D(7) = value;
        }
        return 0.0;
    }
    if (command == TIMER_ADVANCE)
    {
        TIMER_D(8) += 0.1f;
        return 0.0;
    }
    if (command == TIMER_GETABSOLUTETIME)
        return value;
    return -1.0;
}