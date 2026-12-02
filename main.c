//
//  main.c
//  SMMarble
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH   "marbleBoardConfig.txt"
#define FOODFILEPATH    "marbleFoodConfig.txt"
#define FESTFILEPATH    "marbleFestivalConfig.txt"

// board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int lab_index;
static int homeCharge;

// player structure
typedef struct {
    char name[MAX_CHARNAME];
    int pos;
    int credit;
    int energy;
    int flag_exp;       // 0: not in experiment, 1~6: experiment threshold
    int flag_graduate;  // 0: not graduated, 1: graduated
} smm_player_t;

static smm_player_t* smm_players = NULL;

// function prototypes
static void clearInputBuffer(void);
static void waitKeyPress(void);
int isGraduated(void);
void generatePlayers(int n, int initEnergy);
void printGrades(int player);
void goForward(int player, int step);
void printPlayerStatus(void);
float calcAverageGrade(int player);
smmGrade_e takeLecture(int player, char* lectureName, int credit);
void* findGrade(int player, char* lectureName);
int rolldie(int player);
void actionNode(int player);
static void freeAllMemory(void);

// Safe input buffer clearing for both macOS and Windows
static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

static void waitKeyPress(void)
{
    int ch = getchar();
    if (ch != '\n' && ch != EOF)
    {
        clearInputBuffer();
    }
}

// Check if any player is graduated
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (smm_players[i].flag_graduate == 1)
            return 1;
    }
    return 0;
}

// Generate players using dynamic memory allocation
void generatePlayers(int n, int initEnergy)
{
    int i;
    smm_players = (smm_player_t*)malloc(n * sizeof(smm_player_t));
    if (smm_players == NULL)
    {
        printf("[ERROR] failed to allocate memory for players.\n");
        exit(1);
    }

    for (i = 0; i < n; i++)
    {
        printf("Input player %i name : ", i);
        scanf("%199s", smm_players[i].name);
        clearInputBuffer();

        smm_players[i].pos = 0;
        smm_players[i].credit = 0;
        smm_players[i].energy = initEnergy;
        smm_players[i].flag_exp = 0;
        smm_players[i].flag_graduate = 0;
    }
}

// Calculate weighted average grade of the player
float calcAverageGrade(int player)
{
    int i;
    int size = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float weightedSum = 0.0f;

    if (size == 0)
        return 0.0f;

    for (i = 0; i < size; i++)
    {
        void* ptr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(ptr);
        float score = smmObj_getGradeScore(smmObj_getObjectGrade(ptr));
        weightedSum += credit * score;
        totalCredit += credit;
    }

    if (totalCredit == 0)
        return 0.0f;

    return weightedSum / (float)totalCredit;
}

// Print all grade history of the player
void printGrades(int player)
{
    int i;
    int size = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("   --> Printing player %s's grade (average %.2f) ::::\n",
           smm_players[player].name, calcAverageGrade(player));

    for (i = 0; i < size; i++)
    {
        void* ptr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("   => %s (credit:%i) : %s\n",
               smmObj_getObjectName(ptr),
               smmObj_getObjectCredit(ptr),
               smmObj_getGradeName(smmObj_getObjectGrade(ptr)));
    }
}

// Find lecture in player's grade history
void* findGrade(int player, char* lectureName)
{
    int i;
    int size = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < size; i++)
    {
        void* ptr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(ptr), lectureName) == 0)
            return ptr;
    }
    return NULL;
}

// Take lecture and insert generated grade object into player's grade list
smmGrade_e takeLecture(int player, char* lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMGRADE_MAX);
    void* gradeObj = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE,
                                      SMMNODE_TYPE_LECTURE, credit, 0, grade);
    if (gradeObj != NULL)
    {
        smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradeObj);
    }
    return grade;
}

// Print all player status at the beginning of each turn
void printPlayerStatus(void)
{
    int i;
    printf("\n\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* nodePtr = smmdb_getData(LISTNO_NODE, smm_players[i].pos);
        if (smm_players[i].flag_exp > 0)
        {
            printf("%s at %i.%s(exp.), credit: %i, energy: %i\n",
                   smm_players[i].name,
                   smm_players[i].pos,
                   smmObj_getObjectName(nodePtr),
                   smm_players[i].credit,
                   smm_players[i].energy);
        }
        else
        {
            printf("%s at %i.%s, credit: %i, energy: %i\n",
                   smm_players[i].name,
                   smm_players[i].pos,
                   smmObj_getObjectName(nodePtr),
                   smm_players[i].credit,
                   smm_players[i].energy);
        }
    }
    printf("========================== PLAYER STATUS ==========================\n\n");
}

// Roll die (press 'g' to view current player's grade history)
int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c != '\n' && c != EOF)
    {
        clearInputBuffer();
    }

    if (c == 'g' || c == 'G')
    {
        printGrades(player);
    }

    return (rand() % MAX_DIE + 1);
}

// Make player go "step" steps on the board (charge at HOME and check graduation)
void goForward(int player, int step)
{
    int i;
    for (i = 0; i < step; i++)
    {
        smm_players[player].pos = (smm_players[player].pos + 1) % board_nr;
        void* ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
        printf("   => Jump to %s\n", smmObj_getObjectName(ptr));

        if (smm_players[player].pos == 0)
        {
            smm_players[player].energy += homeCharge;
            printf("     -> returned to HOME! energy charged by %i (total : %i)\n",
                   homeCharge, smm_players[player].energy);

            if (smm_players[player].credit >= GRADUATE_CREDIT)
            {
                smm_players[player].flag_graduate = 1;
                break;
            }
        }
    }
}

// Action code when a player stays at a node
void actionNode(int player)
{
    void* ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
    int type = smmObj_getObjectType(ptr);
    char* name = smmObj_getObjectName(ptr);
    int credit = smmObj_getObjectCredit(ptr);
    int energy = smmObj_getObjectEnergy(ptr);

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            char choice[32];
            int decision = -1; // 1: join, 0: drop

            while (decision == -1)
            {
                printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? : ",
                       name, credit, energy);
                scanf("%31s", choice);
                clearInputBuffer();

                if (strcmp(choice, "join") == 0)
                    decision = 1;
                else if (strcmp(choice, "drop") == 0)
                    decision = 0;
                else
                    printf("   -> invalid input! input \"drop\" or \"join\"!\n");
            }

            if (decision == 1)
            {
                if (smm_players[player].energy < energy)
                {
                    printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                           smm_players[player].name, name, smm_players[player].energy, energy);
                }
                else if (findGrade(player, name) != NULL)
                {
                    printf("   -> %s has already taken the lecture %s!!\n",
                           smm_players[player].name, name);
                }
                else
                {
                    smmGrade_e grade = takeLecture(player, name, credit);
                    smm_players[player].energy -= energy;
                    smm_players[player].credit += credit;
                    printf("   -> %s successfully takes the lecture %s with grade %s (average : %.2f), remained energy : %i\n",
                           smm_players[player].name, name, smmObj_getGradeName(grade),
                           calcAverageGrade(player), smm_players[player].energy);
                }
            }
            else
            {
                printf("   -> Player %s drops the lecture %s!\n", smm_players[player].name, name);
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
        {
            smm_players[player].energy += energy;
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, smm_players[player].energy);
            break;
        }

        case SMMNODE_TYPE_LABORATORY:
        {
            if (smm_players[player].flag_exp > 0)
            {
                int exp_result;
                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n",
                       smm_players[player].flag_exp);

                smm_players[player].energy -= energy;
                exp_result = rolldie(player);
                printf("   -> Experiment result : %i, ", exp_result);

                if (exp_result >= smm_players[player].flag_exp)
                {
                    printf("success! %s can exit this lab!\n", smm_players[player].name);
                    smm_players[player].flag_exp = 0;
                }
                else
                {
                    printf("fail T_T. %s needs more experiment......\n", smm_players[player].name);
                }
            }
            else
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
            }
            break;
        }

        case SMMNODE_TYPE_HOME:
        {
            if (smm_players[player].flag_graduate == 1)
            {
                printf("\n\n=======================================================================\n");
                printf("-----------------------------------------------------------------------\n");
                printf("   Congraturation!!!! %s graduates with credits %i (grade:%.2f)!\n",
                       smm_players[player].name, smm_players[player].credit, calcAverageGrade(player));
                printf("-----------------------------------------------------------------------\n");
                printf("=======================================================================\n\n");
                printGrades(player);
            }
            break;
        }

        case SMMNODE_TYPE_GOTOLAB:
        {
            smm_players[player].pos = lab_index;
            smm_players[player].flag_exp = (rand() % MAX_DIE) + 1;
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n",
                   smm_players[player].name);
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            printf("   -> %s gets a food chance! press any key to pick a food card: ",
                   smm_players[player].name);
            waitKeyPress();

            if (food_nr > 0)
            {
                int idx = rand() % food_nr;
                void* foodObj = smmdb_getData(LISTNO_FOODCARD, idx);
                int charge = smmObj_getObjectEnergy(foodObj);
                smm_players[player].energy += charge;
                printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                       smm_players[player].name,
                       smmObj_getObjectName(foodObj),
                       charge,
                       smm_players[player].energy);
            }
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card: ",
                   smm_players[player].name);
            waitKeyPress();

            if (festival_nr > 0)
            {
                int idx = rand() % festival_nr;
                void* festObj = smmdb_getData(LISTNO_FESTCARD, idx);
                printf("   -> MISSION : %s !!\n", smmObj_getObjectName(festObj));
                printf("      (Press any key when mission is ended.)");
                waitKeyPress();
            }
            break;
        }

        default:
            break;
    }
}

// Free all dynamically allocated memory
static void freeAllMemory(void)
{
    int i;
    int totalLists = LISTNO_OFFSET_GRADE + player_nr;

    for (i = 0; i < totalLists; i++)
    {
        while (smmdb_len(i) > 0)
        {
            smmdb_deleteData(i, 0);
        }
    }

    if (smm_players != NULL)
    {
        free(smm_players);
        smm_players = NULL;
    }
}

int main(int argc, const char* argv[])
{
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;

    (void)argc;
    (void)argv;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    player_nr = 0;
    lab_index = 0;
    homeCharge = 18;

    srand((unsigned int)time(NULL));

    // 1. import parameters ---------------------------------------------------------------------------------
    // 1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory.\n", BOARDFILEPATH);
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4)
    {
        void* ptr = smmObj_genObject(name, SMMOBJ_TYPE_BOARD, type, credit, energy, SMMGRADE_AP);
        if (ptr != NULL)
        {
            smmdb_addTail(LISTNO_NODE, ptr);
            printf("    => %i. %s (%s), credit:%i, energy:%i\n",
                   board_nr, name, smmObj_getTypeName(type), credit, energy);

            if (type == SMMNODE_TYPE_LABORATORY)
                lab_index = board_nr;
            else if (type == SMMNODE_TYPE_HOME)
                homeCharge = energy;

            board_nr++;
        }
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr <= 0)
    {
        printf("[ERROR] board configuration is empty.\n");
        return -1;
    }

    // 1-2. food card config
    if ((fp = fopen(FOODFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory.\n", FOODFILEPATH);
        freeAllMemory();
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2)
    {
        void* ptr = smmObj_genObject(name, SMMOBJ_TYPE_FOOD, 0, 0, energy, SMMGRADE_AP);
        if (ptr != NULL)
        {
            smmdb_addTail(LISTNO_FOODCARD, ptr);
            printf("    => %i. %s, charge:%i\n", food_nr, name, energy);
            food_nr++;
        }
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);

    // 1-3. festival card config
    if ((fp = fopen(FESTFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory.\n", FESTFILEPATH);
        freeAllMemory();
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fgets(name, sizeof(name), fp) != NULL)
    {
        size_t len = strlen(name);
        while (len > 0 && (name[len - 1] == '\n' || name[len - 1] == '\r'))
        {
            name[--len] = '\0';
        }
        if (len == 0)
            continue;

        void* ptr = smmObj_genObject(name, SMMOBJ_TYPE_FESTIVAL, 0, 0, 0, SMMGRADE_AP);
        if (ptr != NULL)
        {
            smmdb_addTail(LISTNO_FESTCARD, ptr);
            printf("    => %i. %s\n", festival_nr, name);
            festival_nr++;
        }
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    // 2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("       Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n\n");

    do
    {
        printf("Input No. of players (1 ~ %i) : ", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
        {
            player_nr = -1;
        }
        clearInputBuffer();
    } while (player_nr <= 0 || player_nr > MAX_PLAYER);

    generatePlayers(player_nr, homeCharge);

    // 3. SM Marble game starts ---------------------------------------------------------------------------------
    while (!isGraduated())
    {
        int die_result;

        // 4-1. initial printing
        printPlayerStatus();

        printf("This is %s's turn :::: ", smm_players[turn].name);

        // 4-2. die rolling & 4-3. go forward (if not in experiment)
        if (smm_players[turn].flag_exp == 0)
        {
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);

            goForward(turn, die_result);
        }
        else
        {
            printf("\n");
        }

        // 4-4. take action at the destination node of the board
        actionNode(turn);

        // 4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    freeAllMemory();
    return 0;
}