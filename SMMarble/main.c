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

//player parameters (player index = order of input)
//(structure definitions are only allowed in smm_object.c, so plain arrays are used here)
static int player_nr;
static char player_name[MAX_PLAYER][MAX_CHARNAME];
static int player_position[MAX_PLAYER];     //index of the node where the player stays
static int player_energy[MAX_PLAYER];       //current energy
static int player_credit[MAX_PLAYER];       //accumulated credit
static int player_experiment[MAX_PLAYER];   //1 : in experiment state
static int player_expCriterion[MAX_PLAYER]; //die value needed to finish the experiment

static int graduated_player = -1;           //index of the graduated player (-1 : nobody)



//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
int rolldie(int player);
void actionNode(int player);



//read one line from the keyboard (strip the newline). return 0 at the end of input
static int readLine(char* buf, int size)
{
    size_t len;

    if (fgets(buf, size, stdin) == NULL)
    {
        buf[0] = '\0';
        return 0;
    }
    len = strlen(buf);
    while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r'))
        buf[--len] = '\0';
    return 1;
}

//find the first laboratory node on the board (-1 if there is none)
static int findLabNode(void)
{
    int i;
    for (i=0; i<board_nr; i++)
    {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
            return i;
    }
    return -1;
}



int isGraduated(void)
{
    return (graduated_player >= 0);
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    char buf[MAX_CHARNAME];

    player_nr = n;
    for (i=0; i<n; i++)
    {
        printf("Input player %i's name : ", i+1);
        if (!readLine(buf, sizeof(buf)) || sscanf(buf, "%199s", player_name[i]) != 1)
            sprintf(player_name[i], "Player%i", i+1);  //empty input -> default name

        player_position[i] = 0;             //start at home
        player_energy[i] = initEnergy;
        player_credit[i] = 0;
        player_experiment[i] = 0;
        player_expCriterion[i] = 0;
    }
}


//print all the grade history of the player
void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    void* gradePtr;

    printf("---------- Grade history of %s ----------\n", player_name[player]);
    if (len == 0)
        printf("  (no lecture taken yet)\n");
    for (i=0; i<len; i++)
    {
        gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %s (credit : %i) : %s\n", smmObj_getName(gradePtr), smmObj_getCredit(gradePtr),
               smmObj_getGradeName(smmObj_getGrade(gradePtr)));
    }
    printf("  Total credit : %i / %i\n", player_credit[player], GRADUATE_CREDIT);
    printf("-----------------------------------------------\n");
}


//find the grade record of the lecture from the player's history (NULL if not taken)
void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    void* gradePtr;

    for (i=0; i<len; i++)
    {
        gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//take the lecture : random grade is generated and stored to the player's history
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMGRADE_NUM);
    void* gradePtr = smmObj_genGrade(lectureName, credit, grade);

    if (gradePtr == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr) < 0)
    {
        printf("[ERROR] failed to store the grade of %s\n", lectureName);
        return grade;
    }
    player_credit[player] += credit;
    return grade;
}


//make the player go "step" steps (every passed node name is printed)
void goForward(int player, int step)
{
    int i;
    void* nodePtr;

    printf("  %s moves %i step(s) :", player_name[player], step);
    for (i=0; i<step; i++)
    {
        player_position[player] = (player_position[player] + 1) % board_nr;
        nodePtr = smmdb_getData(LISTNO_NODE, player_position[player]);
        printf(" -> %s", smmObj_getName(nodePtr));

        if (smmObj_getType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            //passing (or arriving at) home : energy is charged
            player_energy[player] += smmObj_getEnergy(nodePtr);
            printf("(home : +%i energy)", smmObj_getEnergy(nodePtr));

            //enough credit + home -> graduated, the game ends immediately
            if (player_credit[player] >= GRADUATE_CREDIT)
            {
                graduated_player = player;
                break;
            }
        }
    }
    printf("\n");
}


//print all player status at the beginning of each turn
void printPlayerStatus(void)
{
    int i;

    printf("\n================== PLAYER STATUS ==================\n");
    for (i=0; i<player_nr; i++)
    {
        printf("  %s : position %i (%s), ", player_name[i], player_position[i],
               smmObj_getName(smmdb_getData(LISTNO_NODE, player_position[i])));
        if (player_experiment[i])
            printf("experiment (need die >= %i), ", player_expCriterion[i]);
        else
            printf("not in experiment, ");
        printf("credit %i, energy %i\n", player_credit[i], player_energy[i]);
    }
    printf("====================================================\n");
}


int rolldie(int player)
{
    char buf[MAX_CHARNAME];

    while (1)
    {
        printf(" Press enter to roll a die (press g to see grade): ");
        if (!readLine(buf, sizeof(buf)))
            break;                      //end of input : just roll
        if (buf[0] == 'g' || buf[0] == 'G')
            printGrades(player);
        else
            break;
    }

    return (rand()%MAX_DIE + 1);
}


//lecture node : take or drop
static void actionLecture(int player, void* nodePtr)
{
    char buf[MAX_CHARNAME];
    char* name = smmObj_getName(nodePtr);
    int credit = smmObj_getCredit(nodePtr);
    int energy = smmObj_getEnergy(nodePtr);
    int take = 0;
    smmGrade_e grade;

    printf("  Lecture %s (credit %i, energy cost %i)\n", name, credit, energy);

    if (findGrade(player, name) != NULL)
    {
        printf("  You already took this lecture.\n");
        return;
    }
    if (player_energy[player] < energy)
    {
        printf("  Not enough energy (current %i).\n", player_energy[player]);
        return;
    }

    while (1)
    {
        printf("  Take the lecture? (t : take, d : drop) : ");
        if (!readLine(buf, sizeof(buf)))
        {
            take = 1;                   //end of input : take
            break;
        }
        if (buf[0] == 't' || buf[0] == 'T' || buf[0] == 'y' || buf[0] == 'Y')
        {
            take = 1;
            break;
        }
        if (buf[0] == 'd' || buf[0] == 'D' || buf[0] == 'n' || buf[0] == 'N')
            break;
    }

    if (take)
    {
        player_energy[player] -= energy;
        grade = takeLecture(player, name, credit);
        printf("  %s took %s -> grade %s (credit %i, energy %i)\n", player_name[player], name,
               smmObj_getGradeName(grade), player_credit[player], player_energy[player]);
    }
    else
        printf("  %s dropped %s.\n", player_name[player], name);
}


//laboratory node : an experiment attempt if the player is in experiment state
static void actionLaboratory(int player, void* nodePtr)
{
    int die;

    if (!player_experiment[player])
    {
        printf("  %s is at the laboratory, but not in an experiment.\n", player_name[player]);
        return;
    }

    printf("  Experiment attempt (need die >= %i, energy cost %i)\n", player_expCriterion[player],
           smmObj_getEnergy(nodePtr));
    die = rolldie(player);
    player_energy[player] -= smmObj_getEnergy(nodePtr);     //energy can become negative
    printf("  Die : %i\n", die);

    if (die >= player_expCriterion[player])
    {
        player_experiment[player] = 0;
        printf("  Experiment succeeded! %s leaves the experiment state. (energy %i)\n",
               player_name[player], player_energy[player]);
    }
    else
        printf("  Experiment failed. %s stays in the laboratory. (energy %i)\n",
               player_name[player], player_energy[player]);
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int type = smmObj_getType(nodePtr);
    int lab, idx;
    char buf[MAX_CHARNAME];
    void* cardPtr;

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
            actionLecture(player, nodePtr);
            break;

        case SMMNODE_TYPE_RESTAURANT:
            player_energy[player] += smmObj_getEnergy(nodePtr);
            printf("  %s eats at %s : +%i energy (energy %i)\n", player_name[player],
                   smmObj_getName(nodePtr), smmObj_getEnergy(nodePtr), player_energy[player]);
            break;

        case SMMNODE_TYPE_LABORATORY:
            actionLaboratory(player, nodePtr);
            break;

        case SMMNODE_TYPE_HOME:
            printf("  %s is at home.\n", player_name[player]);
            break;

        case SMMNODE_TYPE_EXPERIMENT:
            lab = findLabNode();
            if (lab < 0)
            {
                printf("  There is no laboratory on the board. Nothing happens.\n");
                break;
            }
            player_experiment[player] = 1;
            player_expCriterion[player] = rand()%MAX_DIE + 1;
            player_position[player] = lab;
            printf("  Experiment starts! %s moves to %s (need die >= %i to finish)\n", player_name[player],
                   smmObj_getName(smmdb_getData(LISTNO_NODE, lab)), player_expCriterion[player]);
            break;

        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr == 0)
            {
                printf("  There is no food card.\n");
                break;
            }
            idx = rand() % food_nr;
            cardPtr = smmdb_getData(LISTNO_FOODCARD, idx);
            player_energy[player] += smmObj_getEnergy(cardPtr);
            printf("  Food chance! %s eats %s : %+i energy (energy %i)\n", player_name[player],
                   smmObj_getName(cardPtr), smmObj_getEnergy(cardPtr), player_energy[player]);
            break;

        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr == 0)
            {
                printf("  There is no festival card.\n");
                break;
            }
            idx = rand() % festival_nr;
            cardPtr = smmdb_getData(LISTNO_FESTCARD, idx);
            printf("  Festival mission for %s : %s\n", player_name[player], smmObj_getName(cardPtr));
            printf("  Press enter after finishing the mission...");
            readLine(buf, sizeof(buf));
            break;

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    char buf[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int die_result;
    void* objPtr;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));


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
        objPtr = smmObj_genNode(name, type, credit, energy);
        if (objPtr == NULL || smmdb_addTail(LISTNO_NODE, objPtr) < 0)
        {
            printf("[ERROR] invalid board node : %s (type %i)\n", name, type);
            fclose(fp);
            return -1;
        }
        printf("Node %i : %s (type : %s, credit : %i, energy : %i)\n", board_nr, name,
               smmObj_getNodeName((smmNode_e)type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    //the first node must be the home node
    if (board_nr == 0 || smmObj_getType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first node of %s should be a home node.\n", BOARDFILEPATH);
        return -1;
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        objPtr = smmObj_genFoodCard(name, energy);
        if (objPtr == NULL || smmdb_addTail(LISTNO_FOODCARD, objPtr) < 0)
        {
            printf("[ERROR] failed to store the food card : %s\n", name);
            fclose(fp);
            return -1;
        }
        printf("Food card %i : %s (energy : %i)\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        objPtr = smmObj_genFestCard(name);
        if (objPtr == NULL || smmdb_addTail(LISTNO_FESTCARD, objPtr) < 0)
        {
            printf("[ERROR] failed to store the festival card : %s\n", name);
            fclose(fp);
            return -1;
        }
        printf("Festival card %i : %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput the number of players (1 ~ %i) : ", MAX_PLAYER);
        if (!readLine(buf, sizeof(buf)))
        {
            player_nr = 2;              //end of input : default
            break;
        }
        if (sscanf(buf, "%i", &player_nr) != 1)
            player_nr = 0;
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    //initial energy = charging energy of the home node
    generatePlayers(player_nr, smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0)));



    //3. SM Marble game starts ---------------------------------------------------------------------------------
    printf("\n########## SM Marble starts! Collect %i credits and go home! ##########\n", GRADUATE_CREDIT);
    turn = 0;
    while (!isGraduated()) //is anybody graduated?
    {
        //4-1. initial printing
        printPlayerStatus();
        printf("\n>>> %s's turn\n", player_name[turn]);

        if (player_experiment[turn])
        {
            //4-2. in experiment : no moving, try the experiment at the laboratory
            actionNode(turn);
        }
        else
        {
            //4-2. die rolling
            die_result = rolldie(turn);
            printf("  Die : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);
            if (isGraduated())
                break;

            //4-4. take action at the destination node of the board
            actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //5. game over : print the grade history of the graduated player
    printf("\n########## %s graduated! Congratulations! ##########\n", player_name[graduated_player]);
    printGrades(graduated_player);

    return 0;
}
