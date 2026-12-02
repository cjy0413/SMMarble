//
//  smm_object.h
//  SMMarble object
//

#ifndef smm_object_h
#define smm_object_h

typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL,
    SMMNODE_TYPE_MAX
} smmNode_e;

typedef enum {
    SMMOBJ_TYPE_BOARD = 0,
    SMMOBJ_TYPE_GRADE,
    SMMOBJ_TYPE_FOOD,
    SMMOBJ_TYPE_FESTIVAL
} smmObjType_e;

typedef enum {
    SMMGRADE_AP = 0,
    SMMGRADE_A0,
    SMMGRADE_AM,
    SMMGRADE_BP,
    SMMGRADE_B0,
    SMMGRADE_BM,
    SMMGRADE_CP,
    SMMGRADE_C0,
    SMMGRADE_CM,
    SMMGRADE_MAX
} smmGrade_e;

// object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

// member retrieving
char* smmObj_getObjectName(void* ptr);
int smmObj_getObjectType(void* ptr);
int smmObj_getObjectCredit(void* ptr);
int smmObj_getObjectEnergy(void* ptr);
smmGrade_e smmObj_getObjectGrade(void* ptr);

// element to string / score
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade);

#endif /* smm_object_h */