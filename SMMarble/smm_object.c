//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    SMMNODE_TYPE_NUM
#define MAX_GRADE       SMMGRADE_NUM

//object kinds that share the same structure
#define OBJTYPE_NODE    0
#define OBJTYPE_FOOD    1
#define OBJTYPE_FEST    2
#define OBJTYPE_GRADE   3


static char* smmNodeName[MAX_NODETYPE] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

static char* smmGradeName[MAX_GRADE] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};


//one structure that represents node / food card / festival card / grade history
typedef struct smmObject {
    char name[MAX_CHARNAME];    //node name, food name, festival mission, lecture name
    int objType;                //OBJTYPE_xxx
    int type;                   //node type (smmNode_e)
    int credit;                 //credit (lecture node, grade record)
    int energy;                 //consumed / charged energy (node, food card)
    smmGrade_e grade;           //grade (grade record)
} smmObj_t;


//object generation
static smmObj_t* genObj(char* name, int objType)
{
    smmObj_t* obj = (smmObj_t*)malloc(sizeof(smmObj_t));
    if (obj == NULL)
        return NULL;

    memset(obj, 0, sizeof(smmObj_t));
    strncpy(obj->name, name, MAX_CHARNAME-1);
    obj->name[MAX_CHARNAME-1] = '\0';
    obj->objType = objType;

    return obj;
}

void* smmObj_genNode(char* name, int type, int credit, int energy)
{
    smmObj_t* obj;

    if (type < 0 || type >= MAX_NODETYPE)
        return NULL;

    obj = genObj(name, OBJTYPE_NODE);
    if (obj != NULL)
    {
        obj->type = type;
        obj->credit = credit;
        obj->energy = energy;
    }
    return obj;
}

void* smmObj_genFoodCard(char* name, int energy)
{
    smmObj_t* obj = genObj(name, OBJTYPE_FOOD);
    if (obj != NULL)
        obj->energy = energy;
    return obj;
}

void* smmObj_genFestCard(char* name)
{
    return genObj(name, OBJTYPE_FEST);
}

void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade)
{
    smmObj_t* obj = genObj(lectureName, OBJTYPE_GRADE);
    if (obj != NULL)
    {
        obj->credit = credit;
        obj->grade = grade;
    }
    return obj;
}



//member retrieving
char* smmObj_getName(void* obj)
{
    return ((smmObj_t*)obj)->name;
}

int smmObj_getType(void* obj)
{
    return ((smmObj_t*)obj)->type;
}

int smmObj_getCredit(void* obj)
{
    return ((smmObj_t*)obj)->credit;
}

int smmObj_getEnergy(void* obj)
{
    return ((smmObj_t*)obj)->energy;
}

smmGrade_e smmObj_getGrade(void* obj)
{
    return ((smmObj_t*)obj)->grade;
}



//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}
