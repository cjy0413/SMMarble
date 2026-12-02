//
//  smm_object.c
//  SMMarble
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
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f,
    3.4f, 3.0f, 2.7f,
    2.4f, 2.0f, 1.7f
};

typedef struct {
    char name[MAX_CHARNAME];
    smmObjType_e objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObj_object_t;

void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObj_object_t* ptr = (smmObj_object_t*)malloc(sizeof(smmObj_object_t));
    if (ptr == NULL)
    {
        printf("[ERROR] failed to create an object!\n");
        return NULL;
    }

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}

char* smmObj_getObjectName(void* ptr)
{
    smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
    if (objPtr == NULL) return "";
    return objPtr->name;
}

int smmObj_getObjectType(void* ptr)
{
    smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
    if (objPtr == NULL) return -1;
    return objPtr->type;
}

int smmObj_getObjectCredit(void* ptr)
{
    smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
    if (objPtr == NULL) return 0;
    return objPtr->credit;
}

int smmObj_getObjectEnergy(void* ptr)
{
    smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
    if (objPtr == NULL) return 0;
    return objPtr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* ptr)
{
    smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
    if (objPtr == NULL) return SMMGRADE_CM;
    return objPtr->grade;
}

char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE) return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE) return "N/A";
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE) return 0.0f;
    return smmGradeScore[grade];
}