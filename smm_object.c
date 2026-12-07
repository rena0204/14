//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};


typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_nodeGrade_t;


//object generation
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade)
{
    smmObj_nodeGrade_t* ptr = malloc(sizeof(smmObj_nodeGrade_t));
    if (ptr == NULL)
        return NULL;

    strcpy(&ptr->name[0], name);
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}

//member retrieving
char* smmObj_getNodeGradeName(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = ptr;
    return &oPtr->name[0];
}

int smmObj_getNodeGradeType(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = ptr;
    return oPtr->type;
}

int smmObj_getNodeGradeCredit(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = ptr;
    return oPtr->credit;
}
    
int smmObj_getNodeGradeEnergy(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->energy;
}

int smmObj_getNodeGradeGrade(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->grade;
}



//element to string
char* smmObj_getNodeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}


char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}