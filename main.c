//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int lab_pos;         //position of the laboratory node (-1 : no laboratory)


typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int credit;
    int energy;
    int isGraduate;
    int isExperimenting;    //1 : in experiment (stuck in the laboratory)
    int expThreshold;       //die value needed to finish the experiment
} smm_player_t;

static smm_player_t* player = NULL;     //dynamically allocated array of player_nr players


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
int takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void actionNode(int player); //action code when a player stays at a node
int rolldie(int player);


//discard the remaining characters of the current input line
static void clearInputLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

static void* getNode(int pos)
{
    return smmdb_getData(LISTNO_NODE, pos);
}


int isGraduated(void)
{
    int i;
    for (i=0; i<player_nr; i++)
    {
        if (player[i].isGraduate)
            return 1;
    }
    return 0;
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0; i<n; i++)
    {
        printf("Input player %i's name: ", i+1);
        scanf("%199s", player[i].name);     //MAX_CHARNAME-1
        clearInputLine();

        player[i].position = 0;
        player[i].credit = 0;
        player[i].energy = initEnergy;
        player[i].isGraduate = 0;
        player[i].isExperimenting = 0;
        player[i].expThreshold = 0;
    }
}


void printPlayerStatus(void)
{
    int i;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i=0; i<player_nr; i++)
    {
        printf("%s at %i.%s, credit %i, energy %i%s\n",
               player[i].name,
               player[i].position,
               smmObj_getNodeGradeName(getNode(player[i].position)),
               player[i].credit,
               player[i].energy,
               player[i].isExperimenting ? ", (in experiment)" : "");
    }
    printf("===================================================================\n");
}


void printGrades(int player_idx)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player_idx);

    printf("\n--------- %s's grade history ---------\n", player[player_idx].name);
    if (len == 0)
        printf("(no lecture taken)\n");
    for (i=0; i<len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player_idx, i);
        printf("%s, credit %i, grade %s\n",
               smmObj_getNodeGradeName(gradePtr),
               smmObj_getNodeGradeCredit(gradePtr),
               smmObj_getGradeName(smmObj_getNodeGradeGrade(gradePtr)));
    }
    printf("--------------------------------------\n");
}


void* findGrade(int player_idx, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player_idx);

    for (i=0; i<len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player_idx, i);
        if (strcmp(smmObj_getNodeGradeName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//store a random grade into the player's grade history, and returns the grade
int takeLecture(int player_idx, char *lectureName, int credit)
{
    int grade = rand() % (SMMNODE_GRADE_CMINU + 1);
    void* gradePtr = smmObj_genNodeGradeObj(lectureName, SMMNODE_TYPE_LECTURE, credit, 0, grade);

    smmdb_addTail(LISTNO_OFFSET_GRADE + player_idx, gradePtr);
    return grade;
}


//move the player step by step. home energy is supplied whenever the player passes (or arrives at) home.
//if a player with enough credit arrives at home, the player graduates and stops there.
void goForward(int player_idx, int step)
{
    int i;
    smm_player_t* p = &player[player_idx];

    printf("%s : %s", p->name, smmObj_getNodeGradeName(getNode(p->position)));

    for (i=0; i<step; i++)
    {
        void* nodePtr;

        p->position = (p->position + 1) % board_nr;
        nodePtr = getNode(p->position);
        printf(" -> %s", smmObj_getNodeGradeName(nodePtr));

        if (smmObj_getNodeGradeType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            if (p->credit >= GRADUATE_CREDIT)
            {
                p->isGraduate = 1;
                break;
            }
            p->energy += smmObj_getNodeGradeEnergy(nodePtr);
            printf("(energy +%i)", smmObj_getNodeGradeEnergy(nodePtr));
        }
    }
    printf("\n");
}


//returns the die result (1 ~ MAX_DIE), or -1 if the input stream is closed
int rolldie(int player_idx)
{
    int c;

    while (1)
    {
        printf("\n[%s's turn] Press enter to roll a die (press g to see grade): ", player[player_idx].name);
        c = getchar();
        if (c == EOF)
            return -1;
        if (c != '\n')
            clearInputLine();

        if (c == 'g')
            printGrades(player_idx);
        else
            break;
    }

    return (rand()%MAX_DIE + 1);
}


//ask y/n, returns 1 for yes
static int askYesNo(void)
{
    int c;

    while (1)
    {
        c = getchar();
        if (c == EOF)
            return 0;
        if (c != '\n')
            clearInputLine();

        if (c == 'y' || c == 'Y')
            return 1;
        if (c == 'n' || c == 'N')
            return 0;
        printf("Input y or n : ");
    }
}


//action code when a player stays at a node
void actionNode(int player_idx)
{
    smm_player_t* p = &player[player_idx];
    void* nodePtr = getNode(p->position);
    char* name = smmObj_getNodeGradeName(nodePtr);
    int type = smmObj_getNodeGradeType(nodePtr);
    int credit = smmObj_getNodeGradeCredit(nodePtr);
    int energy = smmObj_getNodeGradeEnergy(nodePtr);

    printf("[%s] %s\n", smmObj_getNodeName(type), name);

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            if (findGrade(player_idx, name) != NULL)
            {
                printf("-> %s already took %s.\n", p->name, name);
            }
            else if (p->energy < energy)
            {
                printf("-> %s doesn't have enough energy for %s (needs %i, has %i).\n", p->name, name, energy, p->energy);
            }
            else
            {
                printf("-> Take %s? (credit %i, energy %i) (y : take / n : drop) : ", name, credit, energy);
                if (askYesNo())
                {
                    int grade = takeLecture(player_idx, name, credit);
                    p->credit += credit;
                    p->energy -= energy;
                    printf("-> %s took %s : grade %s (credit +%i, energy -%i)\n",
                           p->name, name, smmObj_getGradeName(grade), credit, energy);
                }
                else
                {
                    printf("-> %s dropped %s.\n", p->name, name);
                }
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
            p->energy += energy;
            printf("-> %s ate at %s : energy +%i\n", p->name, name, energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            //experiment is processed at the beginning of the turn (only when in experiment)
            printf("-> just visiting the laboratory.\n");
            break;

        case SMMNODE_TYPE_HOME:
            //energy is already supplied in goForward()
            break;

        case SMMNODE_TYPE_GOTOLAB:
            if (lab_pos < 0)
            {
                printf("-> there is no laboratory on the board.\n");
                break;
            }
            p->isExperimenting = 1;
            p->expThreshold = rand()%MAX_DIE + 1;
            p->position = lab_pos;
            printf("-> %s goes to %s for an experiment! (success threshold : %i)\n",
                   p->name, smmObj_getNodeGradeName(getNode(lab_pos)), p->expThreshold);
            break;

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;

            if (food_nr == 0)
            {
                printf("-> there is no food card.\n");
                break;
            }
            printf("-> Press enter to pick a food card : ");
            clearInputLine();
            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            p->energy += smmObj_getNodeGradeEnergy(foodPtr);
            printf("-> %s picked %s : energy %+i\n", p->name,
                   smmObj_getNodeGradeName(foodPtr), smmObj_getNodeGradeEnergy(foodPtr));
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;

            if (festival_nr == 0)
            {
                printf("-> there is no festival card.\n");
                break;
            }
            festPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf("-> MISSION : %s\n", smmObj_getNodeGradeName(festPtr));
            printf("-> Press enter after finishing the mission : ");
            clearInputLine();
            break;
        }

        default:
            break;
    }
}


//process an experiment trial. returns the die result if the experiment is finished (the player moves),
//0 if failed (the player stays), or -1 if the input stream is closed
static int tryExperiment(int player_idx)
{
    smm_player_t* p = &player[player_idx];
    int energy = smmObj_getNodeGradeEnergy(getNode(p->position));
    int die_result;

    printf("\n%s is in experiment. (success threshold : %i)", p->name, p->expThreshold);
    die_result = rolldie(player_idx);
    if (die_result < 0)
        return -1;

    p->energy -= energy;
    printf("--> result : %i (energy -%i)\n", die_result, energy);

    if (die_result >= p->expThreshold)
    {
        p->isExperimenting = 0;
        printf("-> experiment succeeded! %s can move.\n", p->name);
        return die_result;
    }

    printf("-> experiment failed. %s stays in the laboratory.\n", p->name);
    return 0;
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int i;
    int turn = 0;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    lab_pos = -1;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* nodePtr = smmObj_genNodeGradeObj(name, type, credit, energy, 0);
        if (smmdb_addTail(LISTNO_NODE, nodePtr) == 0)
        {
            if (type == SMMNODE_TYPE_LABORATORY && lab_pos < 0)
                lab_pos = board_nr;
            board_nr++;
        }
    }
    fclose(fp);

    for (i=0; i<board_nr; i++)
    {
        void* nodePtr = getNode(i);
        printf("=> %i. %s (%s), credit %i, energy %i\n", i,
               smmObj_getNodeGradeName(nodePtr),
               smmObj_getNodeName(smmObj_getNodeGradeType(nodePtr)),
               smmObj_getNodeGradeCredit(nodePtr),
               smmObj_getNodeGradeEnergy(nodePtr));
    }
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] no board node is read.\n");
        return -1;
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        getchar();
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set (name, energy)
        void* foodPtr = smmObj_genNodeGradeObj(name, 0, 0, energy, 0);
        if (smmdb_addTail(LISTNO_FOODCARD, foodPtr) == 0)
        {
            printf("=> %i. %s, energy %i\n", food_nr, name, energy);
            food_nr++;
        }
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        getchar();
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set (mission string)
        void* festPtr = smmObj_genNodeGradeObj(name, 0, 0, 0, 0);
        if (smmdb_addTail(LISTNO_FESTCARD, festPtr) == 0)
        {
            printf("=> %i. %s\n", festival_nr, name);
            festival_nr++;
        }
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput player no. (1 ~ %i): ", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
            player_nr = 0;
        clearInputLine();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);   //grade history lists exist only for MAX_PLAYER players (smm_database.c)

    player = (smm_player_t*)malloc(sizeof(smm_player_t) * player_nr);
    if (player == NULL)
    {
        printf("[ERROR] failed to allocate memory for %i players.\n", player_nr);
        return -1;
    }

    //initial energy is the energy of the home node (first node)
    generatePlayers(player_nr, smmObj_getNodeGradeEnergy(getNode(0)));



    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (!isGraduated()) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling (if not in experiment)
        if (player[turn].isExperimenting)
        {
            die_result = tryExperiment(turn);
        }
        else
        {
            die_result = rolldie(turn);
            if (die_result > 0)
                printf("--> result : %i\n", die_result);
        }
        if (die_result < 0)
            break;

        if (die_result > 0)
        {
            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            if (!player[turn].isGraduate)
                actionNode(turn);
        }

        //4-5. next turn
        if (!player[turn].isGraduate)
            turn = (turn + 1) % player_nr;
    }


    //5. game end ---------------------------------------------------------------------------------
    if (isGraduated())
    {
        printf("\n\n*************************************************\n");
        printf("  %s graduated! (credit %i) GAME OVER\n", player[turn].name, player[turn].credit);
        printf("*************************************************\n");
        printGrades(turn);
    }

    free(player);
    player = NULL;

    return 0;
}
